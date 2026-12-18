#pragma once
#include <string.h>

#include <string>
#include <atomic>
#include <map>
#include <condition_variable>

#include "algo_api.h"
#include "queue/ring_queue.h"
#include "cam_source.h"

#define MAX_AI_RESULT_LENGTH                            (4*1024*1024)
#define ALGO_QUEUE_SIZE                                 (1)
#define ALGO_RESULT_TIMESTAMP_QUEUE_SIZE                (5)

enum AlgoWorkMode
{
    ALGO_CONTINUOUS_RUN_MODE = 0,
    ALGO_SINGLE_RUN_MODE = 1,
    ALGO_SINGLE_REPORT_MODE = 2,
    ALGO_WORK_MODE_MAX,
};

enum AlgoInputFrameType
{
    ALGO_DEPTH_FRAME             = 0x01,
    ALGO_IR_FRAME                = 0x02,
    ALGO_RGB_FRAME               = 0x03,
    ALGO_TRANSFORMED_DEPTH_FRAME = 0x04,
    ALGO_TRANSFORMED_RGB_FRAME   = 0x05,
    ALGO_MAX_RGB_FRAME,
};

typedef enum AlgorithmWrapperReturnEnum
{
    WRAPPER_RET_OK    = 0,
    WRAPPER_RET_ERR   = -1,
    WRAPPER_NOT_FOUND_ALGO = -2,
}ALGO_WRAPPER_RET_E;

enum AlgoFrameResult
{
    ALGO_FRAME_NONE        = -1,
    ALGO_FRAME_CAMERA_AND_RESULT = 0,
    ALGO_FRAME_ONLY_CAMERA = 1,
    ALGO_FRAME_ONLY_RESULT = 2,
};

using AlgoInitializeFunc = ALGO_RET_E (*)(ALGO_INIT_PARAM_T *p_init_param);
using AlgoStartFunc      = ALGO_RET_E (*)(void);
using AlgoStopFunc       = ALGO_RET_E (*)(void);
using AlgoReleaseFunc    = ALGO_RET_E (*)(void);
using AlgoSetParamFunc   = ALGO_RET_E (*)(uint32_t param_id, const char *p_in_param, uint16_t param_len);
using AlgoGetParamFunc   = ALGO_RET_E (*)(uint32_t param_id, const char **p_out_param, uint16_t *p_param_len);
using AlgoPushFrameFunc  = ALGO_RET_E (*)(CAM_JOINT_FRAME_T *p_joint_frame);
using AlgoSetIndicateFunc= ALGO_RET_E (*)(OutputHandleType type, void *p_ind_func);

using AlgoInitializeFuncType = std::function<ALGO_RET_E (ALGO_INIT_PARAM_T *p_init_param)>;
using AlgoStartFuncType      = std::function<ALGO_RET_E (void)>;
using AlgoStopFuncType       = std::function<ALGO_RET_E (void)>;
using AlgoSetParamFuncType   = std::function<ALGO_RET_E (const char *p_in_buf, uint16_t in_buf_len, const char **p_out_buf, uint16_t *p_out__buf_len)>;
using AlgoGetParamFuncType   = std::function<ALGO_RET_E (const char *p_in_buf, uint16_t in_buf_len, const char **p_out_buf, uint16_t *p_out__buf_len)>;
using AlgoPushFrameFuncType  = std::function<ALGO_RET_E (CAM_JOINT_FRAME_T *p_combined_frame)>;
using AlgoReleaseFuncType    = std::function<ALGO_RET_E (void)>;
using AlgoSetIndicateFuncType = std::function<ALGO_RET_E (OutputHandleType type, void *p_ind_func)>;

class AlgoResultFrame
{
public:
    uint64_t result_received_timestamp = 0;
    uint64_t time_sync_enbaled= 0;
    uint64_t steady_timestamp = 0;
    uint64_t local_timestamp  = 0;
    uint32_t frame_index      = 0;
    uint32_t content_len      = 0;
    uint8_t  content[MAX_AI_RESULT_LENGTH];

    AlgoResultFrame() = default;

    AlgoResultFrame(const AlgoResultFrame& other) 
    {
        result_received_timestamp = other.result_received_timestamp;
        time_sync_enbaled = other.time_sync_enbaled;
        steady_timestamp = other.steady_timestamp;
        local_timestamp  = other.local_timestamp;
        frame_index      = other.frame_index;
        content_len      = other.content_len;
        memcpy(content, other.content, content_len);
    }

    AlgoResultFrame& operator=(const AlgoResultFrame& other) 
    {
        if (this != &other) 
        {
            result_received_timestamp = other.result_received_timestamp;
            time_sync_enbaled = other.time_sync_enbaled;
            steady_timestamp = other.steady_timestamp;
            local_timestamp  = other.local_timestamp;
            frame_index      = other.frame_index;
            content_len      = other.content_len;
            memcpy(content, other.content, content_len);
        }
        return *this;
    }
};

struct AlgoCombinedFrame
{
    CameraFrame     *p_cam_frame;
    AlgoResultFrame *p_result;
    AlgoFrameResult frame_result;
AlgoCombinedFrame()
{
    p_cam_frame = new CameraFrame;
    p_result    = new AlgoResultFrame;
    frame_result = ALGO_FRAME_NONE;
}
~AlgoCombinedFrame()
{
    delete p_cam_frame;
    delete p_result;
}
};
using AlgoWrapperResultFuncType = std::function<void (AlgoCombinedFrame *p_combined_frame)>; 

struct AlgoResultTimestamp
{
    uint32_t frame_index;
    uint64_t time_sync_enbaled;
    uint64_t steady_timestamp;
    uint64_t local_timestamp;
};

class AlgoFunc
{
public:
    AlgoFunc() {}
    AlgoInitializeFuncType   p_initialize_ = NULL;
    AlgoStartFuncType        p_start_func_ = NULL;
    AlgoStopFuncType         p_stop_func_  = NULL;

    AlgoSetParamFuncType     p_set_param_func_   = NULL;
    AlgoGetParamFuncType     p_get_param_func_   = NULL;
    AlgoPushFrameFuncType    p_push_frame_func_  = NULL;

    AlgoReleaseFuncType      p_release_func_  = NULL;
    AlgoSetIndicateFuncType  p_set_ind_func_  = NULL;
    void init(void);
    void deinit(void);
    bool is_func_ok(void);

private:
    void reset();
    bool func_ok_ = false;
};

/*The value belows -1 means that the output resolution is same with input*/
struct AlgoInputFrameAttr
{
    AlgoInputFrameAttr()
    {
        width  = -1;
        height = -1;
        enabled = false;
    };
    int32_t width  = -1;
    int32_t height = -1;
    bool    enabled = false;
};

struct SlaveTriggerConfig
{
    std::mutex lock;
    uint64_t signal_timeout_th;

    uint64_t timestamp;
    std::atomic<bool> signal;
};

class AlgorithmWrapper
{
public:
    AlgorithmWrapper();
    ~AlgorithmWrapper();

    ALGO_RET_E start(void);
    ALGO_RET_E stop(void);
    ALGO_RET_E release(void);
    ALGO_RET_E set_param(std::vector<uint8_t> &in_param, std::vector<uint8_t> &out_param);
    ALGO_RET_E get_param(std::vector<uint8_t> &in_param, std::vector<uint8_t> &out_param);

    ALGO_WRAPPER_RET_E get_frame_result(AlgoCombinedFrame **p_combined_frame, int32_t timeout_ms);

    ALGO_WRAPPER_RET_E initialized_ok(void);
    ALGO_WRAPPER_RET_E get_start_stop_state(uint8_t *p_state);

    ALGO_WRAPPER_RET_E get_require_image_type(uint32_t *p_type);
    ALGO_WRAPPER_RET_E get_require_image_type(std::map<uint32_t, AlgoInputFrameAttr> &map);
    ALGO_WRAPPER_RET_E set_require_image_type(AlgoInputFrameType data_type, uint8_t enable);
    ALGO_WRAPPER_RET_E get_require_image_type(AlgoInputFrameType data_type, uint8_t *p_enable);
    
    ALGO_WRAPPER_RET_E set_work_mode(AlgoWorkMode mode);
    ALGO_WRAPPER_RET_E get_work_mode(AlgoWorkMode *p_mode);
    ALGO_WRAPPER_RET_E set_trigger_signal(void);

    ALGO_WRAPPER_RET_E set_result_func_cb(AlgoWrapperResultFuncType p_func);
    void start_algo_thread(void);
    ALGO_WRAPPER_RET_E push_cam_frame_to_algo(CameraFrame *p_cam_frame);
private:

    RingQueue<AlgoCombinedFrame> *p_finish_queue_ = NULL;
    AlgoCombinedFrame *p_latest_algo_result_[2] = {NULL, NULL};
    std::condition_variable   finish_flag_;
    std::mutex  finish_mutex_;

    RingQueue<AlgoCombinedFrame> *p_wait_sync_queue_ = NULL;
    RingQueue<AlgoResultFrame>   *p_result_queue_ = NULL;
    std::condition_variable   sync_flag_;
    std::mutex  sync_mutex_;

    RingQueue<AlgoResultTimestamp> *p_timstamp_queue_ = NULL;

    bool         data_sync_flag_ = false;
    AlgoWorkMode active_mode_ = ALGO_CONTINUOUS_RUN_MODE;
    SlaveTriggerConfig slave_trigger_;

    std::string conf_root_path_;
    AlgoFunc algo_func_;
    bool algo_sync_flag_ = true;
    bool algo_start_stop_flag_ = false;
    std::map<uint32_t, AlgoInputFrameAttr> require_image_attr_map_;

    AlgoWrapperResultFuncType p_result_func_ = NULL;

private:
    void result_func(uint64_t frame_no, const char *p_proc_result, uint32_t result_len);
    ALGO_WRAPPER_RET_E convert_to_joint_frame_to_algo(CameraFrame *p_combined_frame, CAM_JOINT_FRAME_T *p_joint_frame);
    ALGO_WRAPPER_RET_E process_result_with_sync(void);
    ALGO_WRAPPER_RET_E process_result_without_sync(void);
    ALGO_WRAPPER_RET_E process_result(void);
    AlgoFrameResult data_sync(void);
    void process_algo_result_thread(void *p_arg);
};
