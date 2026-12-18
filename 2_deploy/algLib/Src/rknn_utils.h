#ifndef _RKNN_DEMO_UTILS_H
#define _RKNN_DEMO_UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <memory.h>
#include <assert.h>

#include "rknn_api.h"

#define OBJ_CLASS_NUM     80
#define PROP_BOX_SIZE     (5+OBJ_CLASS_NUM)
static const char* LABELS[OBJ_CLASS_NUM]= {
"person",
"bicycle",
"car",
"motorcycle",
"airplane",
"bus",
"train",
"truck",
"boat",
"traffic light",
"fire hydrant",
"stop sign",
"parking meter",
"bench",
"bird",
"cat",
"dog",
"horse",
"sheep",
"cow",
"elephant",
"bear",
"zebra",
"giraffe",
"backpack",
"umbrella",
"handbag",
"tie",
"suitcase",
"frisbee",
"skis",
"snowboard",
"sports ball",
"kite",
"baseball bat",
"baseball glove",
"skateboard",
"surfboard",
"tennis racket",
"bottle",
"wine glass",
"cup",
"fork",
"knife",
"spoon",
"bowl",
"banana",
"apple",
"sandwich",
"orange",
"broccoli",
"carrot",
"hot dog",
"pizza",
"donut",
"cake",
"chair",
"couch",
"potted plant",
"bed",
"dining table",
"toilet",
"tv",
"laptop",
"mouse",
"remote",
"keyboard",
"cell phone",
"microwave",
"oven",
"toaster",
"sink",
"refrigerator",
"book",
"clock",
"vase",
"scissors",
"teddy bear",
"hair drier",
"toothbrush"
};

typedef struct _MODEL_INFO
{
    rknn_context ctx; // rknn context

    rknn_input_output_num io_num;
    rknn_tensor_attr *in_attrs = nullptr; // input tensors` attribute
    rknn_tensor_attr *out_attrs = nullptr; // output tensors` attribute
    rknn_output* pOutputs;
	rknn_input inputs;
    int model_channel;
    int model_width;
    int model_height;
    
    bool is_quant;
} MODEL_INFO;

int rkdemo_model_init(const char *model_path, MODEL_INFO *model_info);
int rkdemo_model_release(MODEL_INFO *model_info);

#endif