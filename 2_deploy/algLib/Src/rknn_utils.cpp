#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <memory.h>
#include <assert.h>

//multi thread support
#include <iostream>
#include <thread>
#include <vector>

#include "rknn_utils.h"
#include "log.h"


static void dump_tensor_attr(rknn_tensor_attr *attr)
{
    Log("  index=%d, name=%s, n_dims=%d, dims=[%d, %d, %d, %d], n_elems=%d, size=%d, fmt=%s, type=%s, qnt_type=%s, "
           "zp=%d, scale=%f.",
           attr->index, attr->name, attr->n_dims, attr->dims[0], attr->dims[1], attr->dims[2], attr->dims[3],
           attr->n_elems, attr->size, get_format_string(attr->fmt), get_type_string(attr->type),
           get_qnt_type_string(attr->qnt_type), attr->zp, attr->scale);
}

static unsigned char *load_data(FILE *fp, size_t ofst, size_t sz)
{
    unsigned char *data;
    int ret;

    data = NULL;

    if (NULL == fp)
    {
        return NULL;
    }

    ret = fseek(fp, ofst, SEEK_SET);
    if (ret != 0)
    {
        Log("blob seek failure.");
        return NULL;
    }

    data = (unsigned char *)malloc(sz);
    if (data == NULL)
    {
        Log("buffer malloc failure.");
        return NULL;
    }
    ret = fread(data, 1, sz, fp);
    return data;
}

static unsigned char *load_model(const char *filename, int *model_size)
{

    FILE *fp;
    unsigned char *data;

    fp = fopen(filename, "rb");
    if (NULL == fp)
    {
        Log("Open file %s failed.", filename);
        return NULL;
    }

    fseek(fp, 0, SEEK_END);
    int size = ftell(fp);
    if (0 == size)
    {
        Log("%s the size of modle file is zero!!!", filename);
        return NULL;
    }
    

    data = load_data(fp, 0, size);

    fclose(fp);

    *model_size = size;
    return data;
}

int set_io_attrs(MODEL_INFO *model_info)
{
    int ret = 0;

    // Query input/output num
    ret = rknn_query(model_info->ctx, RKNN_QUERY_IN_OUT_NUM, &model_info->io_num, sizeof(MODEL_INFO::io_num));
    if (ret != RKNN_SUCC)
    {
        Log("query io_num failed, ret=%d!", ret);
        return -1;
    }
    Log("in_num=%d, out_num=%d.", model_info->io_num.n_input, model_info->io_num.n_output);

    // Query input tensors attribute
    model_info->in_attrs = (rknn_tensor_attr *)malloc(sizeof(rknn_tensor_attr) * model_info->io_num.n_input);
    memset(model_info->in_attrs, 0, sizeof(rknn_tensor_attr) * model_info->io_num.n_input);
    Log("input attributes:");
    for (uint32_t i = 0; i < model_info->io_num.n_input; i++)
    {
        model_info->in_attrs[i].index = i;
        ret = rknn_query(model_info->ctx, RKNN_QUERY_INPUT_ATTR, (model_info->in_attrs) + i, sizeof(rknn_tensor_attr));
        if (ret != RKNN_SUCC)
        {
            Log("query input attr failed, ret=%d!", ret);
            return -1;
        }
        dump_tensor_attr((model_info->in_attrs) + i);
    }

    if (model_info->in_attrs[0].fmt == RKNN_TENSOR_NCHW)
    {
        //Log("model is NCHW input fmt");
        model_info->model_channel = model_info->in_attrs[0].dims[1];
        model_info->model_height = model_info->in_attrs[0].dims[2];
        model_info->model_width = model_info->in_attrs[0].dims[3];
    }
    else
    {
        //Log("model is NHWC input fmt");        
        model_info->model_channel = model_info->in_attrs[0].dims[3];
        model_info->model_height = model_info->in_attrs[0].dims[1];
        model_info->model_width = model_info->in_attrs[0].dims[2];
    }

    // Query output tensors attribute
    model_info->out_attrs = (rknn_tensor_attr *)malloc(sizeof(rknn_tensor_attr) * model_info->io_num.n_output);
    memset(model_info->out_attrs, 0, sizeof(rknn_tensor_attr) * model_info->io_num.n_output);
    Log("output attributes:");
    for (uint32_t i = 0; i < model_info->io_num.n_output; i++)
    {
        model_info->out_attrs[i].index = i;
        ret = rknn_query(model_info->ctx, RKNN_QUERY_OUTPUT_ATTR, (model_info->out_attrs) + i, sizeof(rknn_tensor_attr));
        if (ret != RKNN_SUCC)
        {
            Log("query output attr failed, ret=%d!",ret);
            return -1;
        }
        dump_tensor_attr((model_info->out_attrs) + i);
    }

    if ( model_info->out_attrs[0].qnt_type == RKNN_TENSOR_QNT_AFFINE_ASYMMETRIC && model_info->out_attrs[0].type != RKNN_TENSOR_FLOAT16)
    {
        model_info->is_quant = true;
    }
    else
    {
        model_info->is_quant = false;
    }

    return 0;
}

int rkdemo_model_init(const char *model_path, MODEL_INFO *model_info)
{
    int ret = 0;
    int model_data_size = 0;

    if (model_path == nullptr)
    {
        Log("ERROR model path is null");
        return -1;
    }

    // load model data
    unsigned char *model_data = load_model(model_path, &model_data_size);

    // init rknn context
    ret = rknn_init(&(model_info->ctx), (void *)model_data, model_data_size, 0, nullptr);
    free(model_data);
    if (ret < 0)
    {
        Log("init RKNN model failed! ret=%d", ret);
        return -1;
    }

    // set input/output attributes
    ret = set_io_attrs(model_info);
    if (ret < 0)
    {
        return -1;
    }

    /* Init input tensor */
    model_info->inputs.index = 0;
    model_info->inputs.type = RKNN_TENSOR_UINT8; /* SAME AS INPUT IMAGE */
    model_info->inputs.size = model_info->model_width * model_info->model_height * model_info->model_channel;
    model_info->inputs.fmt = RKNN_TENSOR_NHWC; /* SAME AS INPUT IMAGE */
    model_info->inputs.pass_through = 0;

    /* Init output tensor */
    model_info->pOutputs = new rknn_output[model_info->io_num.n_output];
    memset(model_info->pOutputs, 0, sizeof(rknn_output) * model_info->io_num.n_output);
    for (int i = 0; i < model_info->io_num.n_output; i++)
    {
        model_info->pOutputs[i].index = i;
        model_info->pOutputs[i].want_float = model_info->is_quant;
    }

    return ret;
}

int rkdemo_model_release(MODEL_INFO *model_info)
{
    // release inputs/output attributes
    if (model_info->in_attrs)
    {
        free(model_info->in_attrs);
        model_info->in_attrs = NULL;
    }
    if (model_info->out_attrs)
    {
        free(model_info->out_attrs);
        model_info->out_attrs = NULL;
    }
    if (model_info->pOutputs)
    {
        free(model_info->pOutputs);
        model_info->pOutputs = NULL;
    }
    
    // destroy rknn_context
    if (model_info->ctx != 0)
    {
        rknn_destroy(model_info->ctx);
        model_info->ctx = 0;
    }

    return 0;
}