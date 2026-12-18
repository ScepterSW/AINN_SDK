#include "rknn_inference.h"
#include "log.h"

#include <vector>
#include <string>
#include <opencv2/opencv.hpp>
#include "image_process.h"
#include "post_process_custom.h"
#include "post_process_yolov5.h"
#include "post_process_yolov8.h"
#include "post_process_vzense_box.h"

const int  N_CLASS_COLORS = 20;
unsigned char class_colors[N_CLASS_COLORS][3] = {
    {255, 56, 56},   // 'FF3838'
    {255, 157, 151}, // 'FF9D97'
    {255, 112, 31},  // 'FF701F'
    {255, 178, 29},  // 'FFB21D'
    {207, 210, 49},  // 'CFD231'
    {72, 249, 10},   // '48F90A'
    {146, 204, 23},  // '92CC17'
    {61, 219, 134},  // '3DDB86'
    {26, 147, 52},   // '1A9334'
    {0, 212, 187},   // '00D4BB'
    {44, 153, 168},  // '2C99A8'
    {0, 194, 255},   // '00C2FF'
    {52, 69, 147},   // '344593'
    {100, 115, 255}, // '6473FF'
    {0, 24, 236},    // '0018EC'
    {132, 56, 255},  // '8438FF'
    {82, 0, 133},    // '520085'
    {203, 56, 255},  // 'CB38FF'
    {255, 149, 200}, // 'FF95C8'
    {255, 55, 199}   // 'FF37C7'
};

#define NMS_THRESH 0.45f
#define BOX_THRESH 0.25f

RKNNInference::RKNNInference(ImgProcess& imgprocess):
    m_imgProcess_ref(imgprocess),
#ifdef YOLOV5
    m_postprocess_p(new PostProcessYolov5),
#elif defined YOLOV8
    m_postprocess_p(new PostProcessYolov8),
#elif defined VZENSE_BOX
    m_postprocess_p(new PostProcessVzenseBox),
#else
    m_postprocess_p(new PostProcessCustom),
#endif
    
    m_model_info{0},
    m_conf_thres(BOX_THRESH),
    m_iou_thres(NMS_THRESH),
    m_save_result_img_enable(false)
{}

RKNNInference::~RKNNInference()
{    
    rkdemo_model_release(&m_model_info);
    if (m_postprocess_p)
    {
        delete m_postprocess_p;
        m_postprocess_p = nullptr;
    }
    
}

int RKNNInference::Init(const char* pWeightFilePath)
{
    Log("pWeightFilePath:%s", pWeightFilePath);
    int ret = rkdemo_model_init(pWeightFilePath, &m_model_info);

    return ret;
}

int RKNNInference::SetConf_Thresh(float threshold)
{
    Log("confidence threshold:%f.", threshold);
    m_conf_thres = threshold;
    return 0;
}

int RKNNInference::SetIOU_Thresh(float threshold)
{
    Log("iou threshold:%f.", threshold);
    m_iou_thres = threshold;
    return 0;
}

int RKNNInference::SetSaveResultImgEnable(bool enable)
{
    Log("enable:%d.", enable);
    m_save_result_img_enable = enable;
    return 0;
}

int RKNNInference::Detect(const CameraSingleFrame &img, detect_result_group_t& detect_result_group)
{
    int ret = 0;

    int64_t t0 = LogCustom::GetTimeStampMS();

    m_model_info.inputs.buf = img.p_data;
    ret = rknn_inputs_set(m_model_info.ctx, m_model_info.io_num.n_input, &m_model_info.inputs);

    int64_t t1 = LogCustom::GetTimeStampMS();
    ret = rknn_run(m_model_info.ctx, NULL);
    if(ret < 0)
    {
        Log("result: %d", ret);
        return ret;
    }

    // Get Output
    memset(m_model_info.pOutputs, 0, sizeof(rknn_output) * m_model_info.io_num.n_output);
    for (int i = 0; i < m_model_info.io_num.n_output; i++)
    {
        m_model_info.pOutputs[i].index = i;
        m_model_info.pOutputs[i].want_float = (!m_model_info.is_quant);
    }
    ret = rknn_outputs_get(m_model_info.ctx, m_model_info.io_num.n_output, m_model_info.pOutputs, NULL);
    if (ret < 0)
    {
        Log("rknn_outputs_get fail! ret=%d\n", ret);
        return ret;
    }

    int64_t t2 = LogCustom::GetTimeStampMS();
    m_postprocess_p->Process(&m_model_info, m_conf_thres, m_iou_thres, &detect_result_group);

    rknn_outputs_release(m_model_info.ctx, m_model_info.io_num.n_output, m_model_info.pOutputs);

    int64_t t3 = LogCustom::GetTimeStampMS();    
    if( true == m_save_result_img_enable)
    {
        cv::Mat imgShow = cv::Mat(img.height, img.width, CV_8UC3, img.p_data);
        for (int i = 0; i < detect_result_group.count; i++)
        {
            detect_result_t &det_result = detect_result_group.results[i];

            cv::rectangle(imgShow, cv::Rect(cv::Point(det_result.box.left, det_result.box.top), cv::Point(det_result.box.right, det_result.box.bottom)),
            cv::Scalar(255,255,255));

            m_imgProcess_ref.GetRealBox(det_result.box, det_result.box);
            Log("%s @ (%d %d %d %d) %f",
                det_result.name,
                det_result.box.left, det_result.box.top, det_result.box.right, det_result.box.bottom,
                det_result.prop);
        }
        cv::Mat imgRGB;
        cv::cvtColor(imgShow, imgRGB, cv::COLOR_BGR2RGB);
        cv::imwrite("result.png", imgRGB);
    }
    else
    {
        for (int i = 0; i < detect_result_group.count; i++)
        {
            detect_result_t &det_result = detect_result_group.results[i];

            m_imgProcess_ref.GetRealBox(det_result.box, det_result.box);
            Log("%s @ (%d %d %d %d) %f",
                det_result.name,
                det_result.box.left, det_result.box.top, det_result.box.right, det_result.box.bottom,
                det_result.prop);
        }
    }
    int64_t t4 = LogCustom::GetTimeStampMS();
    Log("cost:%lld %lld %lld %lld %lld", (t4 - t0), (t1 - t0), (t2 - t1), (t3 - t2), (t4 - t3));

    ret = 0;
    return ret;
}