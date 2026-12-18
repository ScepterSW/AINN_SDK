# AI Lib Programming Guide

## 1. AI Lib Overview

AI Lib is the core algorithm module of the AINN camera — an open-source, general-purpose NPU model invocation library. It is responsible for acquiring the required images from the App side and receiving control commands. Internally, it encapsulates the invocation flow of commonly used object detection models to ensure ease of secondary development. After the algorithm computation is complete, the results are reported back to the host-side Scepter SDK via a callback function through the App, enabling efficient data transmission. With AI Lib, users can deploy their own algorithm models easily and quickly.



## 2. AI Lib Flow and Interface Definitions

**Flow Diagram**

![image-20240929110933056](assets/image-20240929110933056.png)

Since the source code is open, developers can freely modify the library's internal code as needed to implement specific functionality. However, the **API interface** function declarations must not be modified; otherwise, the invocation flow between the App and AI Lib will be affected.

**Interface Definitions**

```c++
// Initialization: resources passed in (algorithm resource root directory (default /userdata/algorithm_data), callback function pointer)
ALGO_RET_E algo_initialize(const ALGO_INIT_PARAM_T *p_init_param);
// callback function declaration
std::function<void (uint64_t timestamp, const char *p_proc_result, uint32_t result_len)>; 
	ALGO_PROCESS_CB_FUNC_T process_cb_func;

// Start running
ALGO_RET_E algo_ctrl_start(void);

// Stop running
ALGO_RET_E algo_ctrl_stop(void);

// Push frame: fill in the corresponding image and sensor parameters according to the configured image type (image, type, resolution, intrinsics/extrinsics, etc.)
ALGO_RET_E algo_push_frame(const CAM_JOINT_FRAME_T *p_joint_frame);

// Set parameter, for end-to-end use, freely defined by the customer
ALGO_RET_E algo_set_param(const char *p_in_buf, uint16_t in_buf_len, const char **p_out_buf, uint16_t *p_out_buf_len);

// Get parameter, for end-to-end use, freely defined by the customer
ALGO_RET_E ALGO_RET_E algo_get_param(const char *p_in_buf, uint16_t in_buf_len, const char **p_out_buf, uint16_t *p_out_buf_len);
```

## 3. AI Lib Code Description

### 3.1 Directory

> Download link for the AINN camera development kit: https://github.com/ScepterSW/AINN_SDK

The sample code is included in the AINN camera development kit, at the path: AINN_SDK/2_deploy/algLib.

Directory structure:

```
├── 3rdparty
│   ├── jsoncpp
│   └── opencv
├── Config
│   └── config.json
├── CMakeLists.txt
├── Include
│   ├── alg_api.h
│   ├── alg_define.h
│   └── alg_types.h
└── Src
    ├── alg_api.cpp
    ├── alg_impl.cpp
    ├── alg_impl.h
    ├── image_process.cpp
    ├── image_process.h
    ├── log.cpp
    ├── log.h
    ├── Postprocess
    │   ├── post_process.cpp
    │   ├── post_process_custom.cpp
    │   ├── post_process_custom.h
    │   ├── post_process.h
    │   ├── post_process_vzense_box.cpp
    │   ├── post_process_vzense_box.h
    │   ├── post_process_yolov5.cpp
    │   └── post_process_yolov5.h
    │   ├── post_process_yolov8.cpp
    │   └── post_process_yolov8.h
    ├── rknn_inference.cpp
    ├── rknn_inference.h
    ├── rknn_utils.cpp
    ├── rknn_utils.h
    ├── serialization.cpp
    ├── serialization.h
    ├── stoppable_thread.cpp
    └── stoppable_thread.h
```

File descriptions:

- 3rdparty: Dependent third-party libraries

  - jsoncpp: Used for parsing and generating JSON data
  - opencv: Used for image data processing

- Config: Algorithm configuration files

  - config.json: Used to configure algorithm-related parameters

- CMakeLists.txt: Build configuration file for algLib

- Include

  - alg_api.h: Interface definition file
  - alg_define.h: Defines the enums and structures used in the interfaces
  - alg_types.h: Defines the enums and structures used internally by the lib

- Src

  - alg_api.cpp/h: Interface function implementation files
  - alg_impl.cpp/h: Algorithm library management files
  - image_process.cpp/h: Image preprocessing files
  - log.cpp/h: Algorithm log files
  - Postprocess: Model post-processing files, parse model detection results
    - post_process.cpp/h: Model post-processing virtual base class files
    - post_process_custom.cpp/h: User-defined model post-processing files
    - post_process_vzense_box.cpp/h: Post-processing files for the vzense prebuilt camera box model
    - post_process_yolov5.cpp/h: Post-processing files for the yolov5 model
    - post_process_yolov8.cpp/h: Post-processing files for the yolov8 model
  - rknn_inference.cpp/h: Model prediction processing files for rknn models
  - rknn_utils.cpp/h: Model prediction processing utility files for rknn models
  - serialization.cpp/h: Sample files for parsing and generating algorithm results and parameters in JSON format
  - stoppable_thread.cpp/h: Encapsulated thread utility files
  
  
  

### 3.2 Class Diagram and Sequence Diagram

**Class Diagram**

<img src="assets/class.png" alt="class" style="zoom: 67%;" />

**Sequence Diagram**

<img src="assets/sequence.png" alt="sequence" style="zoom:67%;" />



### 3.3 Usage Reference

The sample code is a routine for detecting the position of a camera box. The code uses the color image for object detection, outputs the predicted object box, and then on the aligned depth image computes the mean point cloud value of the region corresponding to the object box. The mean point cloud value of the object box is the detected position of the camera box. The processing flow of the code is roughly as follows:

<img src="assets/AI_Lib_use_process.png" alt="AI_Lib_use_process" style="zoom:80%;" />

When using AI Lib to detect the position of other categories of objects, you only need to make simple modifications according to the following instructions to easily implement the corresponding functionality.

**Reading and writing algorithm parameters:**

Before the algorithm receives images and starts processing, it is necessary to read and write parameters first to ensure the algorithm's effectiveness. The relevant code is in the file alg_api.cpp, with the specific functions as follows:

```c++
// Write parameter
ALGO_RET_E algo_set_param(const char *p_in_buf, uint16_t in_buf_len, const char **p_out_buf, uint16_t *p_out_buf_len)

// Read parameter
ALGO_RET_E algo_get_param(const char *p_in_buf, uint16_t in_buf_len, const char **p_out_buf, uint16_t *p_out_buf_len)
```

**Image preprocessing:**

In the example, the image input by the App to the algorithm may differ from the model's required input image in attributes such as size and pixel format. Therefore, before inputting the image to the model, the algorithm must preprocess the image according to the model's requirements to satisfy the model's needs. In actual engineering, you can modify it according to your own requirements.

The relevant code is in the file image_process.cpp, with the specific function as follows:

```c++
int ImgProcess::ProcessData()
{
    int result = ALGO_RET_GET_FRAME_TIMEOUT;
    unique_lock<mutex> lk(m_mutex);
    if (false == m_cv.wait_for(lk, std::chrono::milliseconds(1000), [this] {
        return 0 != m_frame_input[0].frame_no; }))
    {
        return result;
    }    

    m_frame_Inference.frame_no = m_frame_input[0].frame_no;
    m_frame_Inference.timestamp = m_frame_input[0].timestamp;
    memcpy(m_frame_Inference.p_data + LABEL_BORDER * m_frame_Inference.width * GetElemSize(m_frame_Inference.pixel_format), m_frame_input[0].p_data, m_frame_input[0].data_len);
    SwapFrame(m_frame_input[1], m_frame_Depth);

    m_frame_input[0].frame_no = 0;

    return 0;
}
```

**Model prediction:**

Model prediction is the process of inputting an image that meets the requirements into the NPU model and obtaining the model results. The relevant code is in the file rknn_inference.cpp, with the specific function as follows:

```c++
int RKNNInference::Detect(const CameraSingleFrame &img, detect_result_group_t& detect_result_group)
{
	memcpy(m_model_info.inputs[0].buf, img.p_data, img.data_len);
    int ret = rknn_inputs_set(m_model_info.ctx, m_model_info.n_input, m_model_info.inputs);
    
    // Model prediction
    ret = rknn_run(m_model_info.ctx, NULL);
    if(ret < 0)
    {
        Log("result: %d", ret);
        return ret;
    }
    
    // Post-processing
    int m_postprocess_p->Process(&m_model_info, m_conf_thres, m_iou_thres, &detect_result_group);

    return ret;
}
```

To replace the model, please refer to [2.5 C/C++ Model Verification] in the document "AINN Camera Quick Start Guide.pdf".

**Model prediction post-processing:**

Model prediction post-processing parses the output of the RKNN model into an understandable format (for object detection models, this includes predicted box positions, class scores, etc.) and performs NMS filtering.

The relevant code is in the files Postprocess/post_process_xxx.cpp. In the file Postprocess/post_process_custom.cpp, users can implement custom post-processing, with the specific function as follows:

```c++
int PostProcessCustom::Process(MODEL_INFO *model_info, float conf_threshold, float nms_threshold, detect_result_group_t *od_results)
{
    Log("A custom implementation is required.");

    return 0;
}
```

**Fusion processing of model results and depth image:**

In the example, combining the model's object detection results with the depth image allows further computation of the detected object's position information. The relevant code is in the file alg_impl.cpp, with the specific function as follows:

```C++
void ALG_Impl::Run()
{
    // Image preprocessing
    int result = m_imgprocess.ProcessData();
    if (ALGO_RET_OK == result)
    {
        CameraSingleFrame frame;
        m_imgprocess.GetInferenceImg(frame);
		
        // Model detection
        detect_result_group_t detect_result_group = {0};
        result = m_inference.Detect(frame, detect_result_group);
        if(0 != result)
        {
            SetInfo(Log("Detect:%d is failed.", result));
        }
		
        // Fusion processing of model results and depth image, compute position information
        m_imgprocess.GetDepthImg(frame);
        cv::Mat depth = cv::Mat(frame.height, frame.width, CV_16UC1, frame.p_data);
        for (int i = 0; i < detect_result_group.count; i++)
        {
            detect_result_t& det_result = detect_result_group.results[i];
            cv::Rect detectBox = cv::Rect(det_result.box.left, det_result.box.top, (det_result.box.right - det_result.box.left), (det_result.box.bottom - det_result.box.top));
            m_imgprocess.UpdatePointCloud(depth, detectBox, det_result.centerPosInWorld);
        }
		
        // Result callback
        CallBackFunc(frame.timestamp, detect_result_group);
    }
    else
    {
        SetInfo(result);
    }
}
```

**Algorithm result callback:**

The algorithm execution results are passed to the App through the callback function. The relevant code is in the file alg_impl.cpp, with the specific function as follows:

```c++
void ALG_Impl::CallBackFunc(uint64_t timestamp, const detect_result_group_t& detect__result_group)
{
    if (nullptr != m_p_callback_func)
    {
        uint8_t *pBuf = m_result_buf.get();
        char *jsonData = (char *)(pBuf);
        Serialization serialization;
        uint32_t jsonLen = 0;
        // Format the algorithm results using JSON
        serialization.GetResultJson(jsonData, jsonLen, detect__result_group);

        {
            lock_guard<mutex> lk(m_mutex);
            m_p_callback_func(timestamp, (const char *)pBuf, jsonLen);
        }

        Log("timestamp:%" PRIu64 ", jsonLen:%d, pBuf:%s", timestamp, jsonLen, pBuf);
    }
}
```
