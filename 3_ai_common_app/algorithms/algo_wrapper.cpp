#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <thread>
#include <fcntl.h>

#include <thread>
#include "dlfcn.h"
#include "log/device_log.h"
#include "algo_wrapper.h"
#include "misc/misc_func.h"
#include "file/file_common_op.h"

void AlgoFunc::init()
{
    p_initialize_ = algo_initialize;
    p_start_func_ = algo_ctrl_start;
    p_stop_func_ = algo_ctrl_stop;
    p_set_param_func_ = algo_set_param;
    p_get_param_func_ = algo_get_param;
    p_push_frame_func_ = algo_push_frame;

    p_release_func_ = algo_release;

    func_ok_ = true;
}

void AlgoFunc::deinit(void)
{
    func_ok_ = false;
}

bool AlgoFunc::is_func_ok(void)
{
    return func_ok_;
}

void AlgoFunc::reset()
{
    p_initialize_ = NULL;
    p_start_func_ = NULL;
    p_stop_func_  = NULL;

    p_set_param_func_   = NULL;
    p_get_param_func_   = NULL;
    p_push_frame_func_  = NULL;
    p_release_func_  = NULL;
    func_ok_ = false;
}

AlgorithmWrapper::AlgorithmWrapper()
{
    AlgoWarnLog("Start linking the algorithm library\n");
    p_wait_sync_queue_ = new RingQueue<AlgoCombinedFrame>(ALGO_QUEUE_SIZE);
    p_finish_queue_    = new RingQueue<AlgoCombinedFrame>(ALGO_QUEUE_SIZE);
    p_result_queue_    = new RingQueue<AlgoResultFrame>(ALGO_QUEUE_SIZE);
    p_timstamp_queue_  = new RingQueue<AlgoResultTimestamp>(ALGO_RESULT_TIMESTAMP_QUEUE_SIZE);

    p_latest_algo_result_[0] = new AlgoCombinedFrame;
    p_latest_algo_result_[1] = new AlgoCombinedFrame;
    algo_func_.init();
    if(!algo_func_.is_func_ok())
    {
        AlgoWarnLog("Algo function initialized failed\n");
        algo_func_.deinit();
        return;
    }
    ALGO_INIT_PARAM_T init_param;
    std::string algRootDir = get_exe_path();
    algRootDir += "/../";
    init_param.p_alg_root_dir  = algRootDir.c_str();
    init_param.process_cb_func = std::bind(&AlgorithmWrapper::result_func, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
    AlgoWarnLog("Algorithm initialized by the path:%s\n", algRootDir.c_str());
    algo_func_.p_initialize_(&init_param);

    slave_trigger_.timestamp = 0;
    slave_trigger_.signal_timeout_th = 1000;//ms
    slave_trigger_.signal.store(false, std::memory_order_release);

    uint8_t auto_start_flag = true;
    uint8_t work_mode       = ALGO_CONTINUOUS_RUN_MODE;

    if(auto_start_flag)
    {
        AlgoWarnLog("Start algorithm module working\n");
        start();
    }
    else
    {
        AlgoWarnLog("Stop algorithm module working\n");
        stop();
    }
    if(work_mode >= ALGO_CONTINUOUS_RUN_MODE || work_mode < ALGO_WORK_MODE_MAX)
    {
        active_mode_ = AlgoWorkMode(work_mode);
    }
}

AlgorithmWrapper::~AlgorithmWrapper()
{
    delete p_wait_sync_queue_;
    delete p_finish_queue_;
    delete p_result_queue_;
    delete p_timstamp_queue_;
    for(uint8_t i=0; i<2; i++)
    {
        delete p_latest_algo_result_[i];
    }

    algo_func_.deinit();
}

ALGO_RET_E AlgorithmWrapper::start(void)
{
    if((!algo_func_.is_func_ok()) || (!algo_func_.p_start_func_))
    {
        return ALGO_RET_FAIL;
    }
    ALGO_RET_E ret = algo_func_.p_start_func_();
    if(ret == ALGO_RET_OK)
    {
        algo_start_stop_flag_ = true;
        return ret;
    }
    return ret;
}

ALGO_RET_E AlgorithmWrapper::stop(void)
{
    if((!algo_func_.is_func_ok()) || (!algo_func_.p_stop_func_))
    {
        return ALGO_RET_FAIL;
    }
    ALGO_RET_E ret = algo_func_.p_stop_func_();
    if(ret == ALGO_RET_OK)
    {
        algo_start_stop_flag_ = false;
        return ret;
    }
    return ret;
}

ALGO_RET_E AlgorithmWrapper::release(void)
{
    if((!algo_func_.is_func_ok()) || (!algo_func_.p_release_func_))
    {
        return ALGO_RET_FAIL;
    }
    ALGO_RET_E ret = algo_func_.p_release_func_();
    if(ret == ALGO_RET_OK)
    {
        return ret;
    }
    return ret;
}

ALGO_WRAPPER_RET_E AlgorithmWrapper::get_start_stop_state(uint8_t *p_state)
{
    (*p_state) = algo_start_stop_flag_;
    return WRAPPER_RET_OK;
}

ALGO_RET_E AlgorithmWrapper::set_param(std::vector<uint8_t> &in_param, std::vector<uint8_t> &out_param)
{
    if((!algo_func_.is_func_ok()) || (!algo_func_.p_set_param_func_))
    {
        return ALGO_RET_FAIL;
    }

    const char* pOut = nullptr;
    uint16_t outLen = 0;
    ALGO_RET_E ret = algo_func_.p_set_param_func_((const char*)in_param.data(), (uint16_t)in_param.size(), &pOut, &outLen);
    if(ret == ALGO_RET_OK)
    {
        out_param.resize(outLen);
        memcpy(out_param.data(), pOut, outLen);
        return ret;
    }
    AlgoWarnLog("Set param return=%d\n", ret);
    return ret;    
}

ALGO_RET_E AlgorithmWrapper::get_param(std::vector<uint8_t> &in_param, std::vector<uint8_t> &out_param)
{
    if((!algo_func_.is_func_ok()) || (!algo_func_.p_get_param_func_))
    {
        return ALGO_RET_FAIL;
    }

    const char* pOut = nullptr;
    uint16_t outLen = 0;
    ALGO_RET_E ret = algo_func_.p_get_param_func_((const char*)in_param.data(), (uint16_t)in_param.size(), &pOut, &outLen);
    if(ret == ALGO_RET_OK)
    {
        out_param.resize(outLen);
        memcpy(out_param.data(), pOut, outLen);
        return ret;
    }
    AlgoWarnLog("Get param returns=%d\n", ret);
    return ret;
}


ALGO_WRAPPER_RET_E AlgorithmWrapper::set_require_image_type(AlgoInputFrameType data_type, uint8_t enable)
{
#define SET_ENABLE_DISABLE_FRAME(image_map, target_item, en, item, numr_bit)\
                                if(item == target_item)\
                                {\
                                    uint32_t item_key = numr_bit;\
                                    image_map[item_key].enabled = en;\
                                }

    SET_ENABLE_DISABLE_FRAME(require_image_attr_map_, ALGO_DEPTH_FRAME, enable, data_type, TF_DEPTH_FRAME);
    SET_ENABLE_DISABLE_FRAME(require_image_attr_map_, ALGO_IR_FRAME, enable, data_type, TF_IR_FRAME);
    SET_ENABLE_DISABLE_FRAME(require_image_attr_map_, ALGO_RGB_FRAME, enable, data_type, TF_RGB_FRAME);

    SET_ENABLE_DISABLE_FRAME(require_image_attr_map_, ALGO_TRANSFORMED_DEPTH_FRAME, enable, data_type, TF_DEPTH_TRANSFORMED_2_RGB_SPACE_FRAME);
    // SET_ENABLE_DISABLE_FRAME(require_image_attr_map_, ALGO_TRANSFORMED_IR_FRAME,    enable, data_type, TF_IR_TRANSFORMED_2_RGB_SPACE_FRAME);
    SET_ENABLE_DISABLE_FRAME(require_image_attr_map_, ALGO_TRANSFORMED_RGB_FRAME,   enable, data_type, TF_RGB_TRANSFORMED_2_DEPTH_SPACE_FRAME);
    
    return WRAPPER_RET_OK;
}

ALGO_WRAPPER_RET_E AlgorithmWrapper::get_require_image_type(AlgoInputFrameType data_type, uint8_t *p_enable)
{
#define GET_ENABLE_DISABLE_FRAME(image_map, target_item, en, item, numr_bit)\
                                if(item == target_item)\
                                {\
                                    uint32_t item_key = numr_bit;\
                                    auto tmp_attr_iter = image_map.find(item_key);\
                                    if(tmp_attr_iter == image_map.end())\
                                    {\
                                        image_map[item_key].enabled = false;\
                                    }\
                                    en = image_map[item_key].enabled;\
                                }
    GET_ENABLE_DISABLE_FRAME(require_image_attr_map_, ALGO_DEPTH_FRAME, *p_enable, data_type, TF_DEPTH_FRAME);
    GET_ENABLE_DISABLE_FRAME(require_image_attr_map_, ALGO_IR_FRAME, *p_enable, data_type, TF_IR_FRAME);
    GET_ENABLE_DISABLE_FRAME(require_image_attr_map_, ALGO_RGB_FRAME, *p_enable, data_type, TF_RGB_FRAME);

    GET_ENABLE_DISABLE_FRAME(require_image_attr_map_, ALGO_TRANSFORMED_DEPTH_FRAME, *p_enable, data_type, TF_DEPTH_TRANSFORMED_2_RGB_SPACE_FRAME);
    // GET_ENABLE_DISABLE_FRAME(require_image_attr_map_, ALGO_TRANSFORMED_IR_FRAME,    *p_enable, data_type, TF_IR_TRANSFORMED_2_RGB_SPACE_FRAME);
    GET_ENABLE_DISABLE_FRAME(require_image_attr_map_, ALGO_TRANSFORMED_RGB_FRAME,   *p_enable, data_type, TF_RGB_TRANSFORMED_2_DEPTH_SPACE_FRAME);
    return WRAPPER_RET_OK;
}

ALGO_WRAPPER_RET_E AlgorithmWrapper::get_require_image_type(uint32_t *p_type)
{
    uint32_t require_image_type = TF_FRAME_NULL;
    for(auto iter = require_image_attr_map_.begin(); iter != require_image_attr_map_.end(); iter ++)
    {
        if(iter->second.enabled)
        {
            require_image_type |= iter->first;
        }
    }
    *p_type = require_image_type;
    return WRAPPER_RET_OK;
}

ALGO_WRAPPER_RET_E AlgorithmWrapper::get_require_image_type(std::map<uint32_t, AlgoInputFrameAttr> &map)
{
    map = require_image_attr_map_;
    return WRAPPER_RET_OK;
}

ALGO_WRAPPER_RET_E AlgorithmWrapper::set_work_mode(AlgoWorkMode mode)
{
    active_mode_ = mode;
    return WRAPPER_RET_OK;
}

ALGO_WRAPPER_RET_E AlgorithmWrapper::get_work_mode(AlgoWorkMode *p_mode)
{
    *p_mode = active_mode_;
    return WRAPPER_RET_OK;
}

ALGO_WRAPPER_RET_E AlgorithmWrapper::set_trigger_signal(void)
{
    std::unique_lock<std::mutex> lock(slave_trigger_.lock);
    if(active_mode_ == ALGO_CONTINUOUS_RUN_MODE)
    {
        AlgoWarnLog("The trigger signal is invalid in continuous mode\n");
        slave_trigger_.signal.store(false, std::memory_order_release);
        return WRAPPER_RET_ERR;
    }
    else if ( active_mode_ == ALGO_SINGLE_REPORT_MODE)
    {
        AlgoWarnLog("Send the trigger signal in single report mode\n");
        slave_trigger_.timestamp = __MY_MONO_TIMESTAMP__;
        slave_trigger_.signal.store(true, std::memory_order_release);
        return WRAPPER_RET_OK;
    }
    AlgoWarnLog("Send the trigger signal in single run mode\n");
    slave_trigger_.timestamp = __MY_MONO_TIMESTAMP__;
    slave_trigger_.signal.store(true, std::memory_order_release);
    return WRAPPER_RET_OK;
}

ALGO_WRAPPER_RET_E AlgorithmWrapper::set_result_func_cb(AlgoWrapperResultFuncType p_func)
{
    p_result_func_ = p_func;
    return WRAPPER_RET_OK;
}

ALGO_WRAPPER_RET_E AlgorithmWrapper::convert_to_joint_frame_to_algo(CameraFrame *p_cam_frame, CAM_JOINT_FRAME_T *p_joint_frame)
{
    DEVICE_ENTER_FUNCTION(convert_to_joint_frame_to_algo);
    //Fill intrinsic parameters
    LENS_PARAMETERS_T *p_len_para = &p_joint_frame->lens_parameters;
    CameraIntrinsicParameters *p_TofParameters = &p_cam_frame->head.TofParameters;
    CameraIntrinsicParameters *p_RgbParameters = &p_cam_frame->head.RgbParameters;
    CameraExtrinsicParameters *p_ExtrinsicParameters = &p_cam_frame->head.ExtrinsicParameters;

    for(uint32_t i=0; i<ROTATION_PARA_SIZE; i++)
    {
        p_len_para->rotation[i] = p_ExtrinsicParameters->rotation[i];
    }
    for(uint32_t i=0; i<TRANSLATION_PARA_SIZE; i++)
    {
        p_len_para->translation[i] = p_ExtrinsicParameters->translation[i];
    }

    if(p_cam_frame->depth_frame.is_valid() || p_cam_frame->ir_frame.is_valid())
    {
        /*If input depth frame which is transformed to rgb space, use the rgb intrinsic parameter.Else to set original depth intrinsic parameter*/
        if (p_cam_frame->depth_frame.frame_type == CAMERA_TRANSFORM_DEPTH_IMG_TO_COLOR_SENSOR_FRAME)
        {
            p_len_para->tofIntrinsic[0] = p_RgbParameters->cx; //cx
            p_len_para->tofIntrinsic[1] = p_RgbParameters->cy; //cy
            p_len_para->tofIntrinsic[2] = p_RgbParameters->fx; //fx
            p_len_para->tofIntrinsic[3] = p_RgbParameters->fy; //fy
        }
        else
        {
            p_len_para->tofIntrinsic[0] = p_TofParameters->cx; //cx
            p_len_para->tofIntrinsic[1] = p_TofParameters->cy; //cy
            p_len_para->tofIntrinsic[2] = p_TofParameters->fx; //fx
            p_len_para->tofIntrinsic[3] = p_TofParameters->fy; //fy 
        }
    }

    if(p_cam_frame->rgb_frame.is_valid())
    {
        /*If input rgb frame which is transformed to depth space, use the depth intrinsic parameter.Else to set original rgb intrinsic parameter*/
        if ( p_cam_frame->rgb_frame.frame_type == CAMERA_TRANSFORM_COLOR_IMG_TO_DEPTH_SENSOR_FRAME )
        {
            p_len_para->colorIntrinsic[0] = p_TofParameters->cx; //cx
            p_len_para->colorIntrinsic[1] = p_TofParameters->cy; //cy
            p_len_para->colorIntrinsic[2] = p_TofParameters->fx; //fx
            p_len_para->colorIntrinsic[3] = p_TofParameters->fy; //fy
        }
        else
        {
            p_len_para->colorIntrinsic[0] = p_RgbParameters->cx; //cx
            p_len_para->colorIntrinsic[1] = p_RgbParameters->cy; //cy
            p_len_para->colorIntrinsic[2] = p_RgbParameters->fx; //fx
            p_len_para->colorIntrinsic[3] = p_RgbParameters->fy; //fy
        }
    }
    uint32_t frame_index      = p_cam_frame->head.frame_index;
    uint64_t steady_timestamp = p_cam_frame->head.steady_timestamp; 

    AlgoResultTimestamp *p_result_timestamp  = p_timstamp_queue_->p_buf_in_[0];
    p_result_timestamp->frame_index       = p_cam_frame->head.frame_index;
    p_result_timestamp->time_sync_enbaled = p_cam_frame->head.time_sync_enabled;
    p_result_timestamp->steady_timestamp  = p_cam_frame->head.steady_timestamp;
    p_result_timestamp->local_timestamp   = p_cam_frame->head.local_timestamp;
    p_timstamp_queue_->push(&p_timstamp_queue_->p_buf_in_[0]);



    p_joint_frame->frame_cnt = 0;
    
    ImageFrame *p_rgb_frame = &p_cam_frame->rgb_frame;
    if(p_rgb_frame->is_valid())
    {
        CAM_SINGLE_FRAME_T *p_single_frame = &p_joint_frame->p_frame[p_joint_frame->frame_cnt];

        p_single_frame->frame_no   = frame_index;
        p_single_frame->timestamp  = steady_timestamp;
        if(p_rgb_frame->frame_type == CAMERA_COLOR_FRAME)
        {
            p_single_frame->frame_type = FRAME_TYPE_E::FRAME_RGB;
        }
        else
        {
            p_single_frame->frame_type = FRAME_TYPE_E::FRAME_TRANSFORM_COLOR_IMG_TO_DEPTH_SENSOR;
        }
        //p_rgb_frame->pixel_format should be a rule for filling the value for p_single_frame
        p_single_frame->pixel_format = ALGO_PIXEL_FORMAT_E::ALGO_PIXEL_FORMAT_RGB_888;
        p_single_frame->width      = p_rgb_frame->width;
        p_single_frame->height     = p_rgb_frame->height;
        p_single_frame->data_len   = p_rgb_frame->p_data_buf.size();
        p_single_frame->p_data     = p_rgb_frame->p_data_buf.data();

        p_joint_frame->frame_cnt++;
        // AlgoInfoLog("Push rgb frame to algorithm, frame_type:%d \n", p_single_frame->frame_type);
    }

    ImageFrame *p_depth_frame = &p_cam_frame->depth_frame;
    if(p_depth_frame->is_valid())
    {
        CAM_SINGLE_FRAME_T *p_single_frame = &p_joint_frame->p_frame[p_joint_frame->frame_cnt];

        p_single_frame->frame_no   = frame_index;
        p_single_frame->timestamp  = steady_timestamp;
        if(p_depth_frame->frame_type == CAMERA_DEPTH_FRAME)
        {
            p_single_frame->frame_type = FRAME_TYPE_E::FRAME_DEPTH;
        }
        else
        {
            p_single_frame->frame_type = FRAME_TYPE_E::FRAME_TRANSFORM_DEPTH_IMG_TO_COLOR_SENSOR;
        }
        p_single_frame->pixel_format = ALGO_PIXEL_FORMAT_E::ALGO_PIXEL_FORMAT_DEPTH_MM16;
        p_single_frame->width      = p_depth_frame->width;
        p_single_frame->height     = p_depth_frame->height;
        p_single_frame->data_len   = p_depth_frame->p_data_buf.size();
        p_single_frame->p_data     = p_depth_frame->p_data_buf.data();

        p_joint_frame->frame_cnt++;
        // AlgoInfoLog("Push depth frame to algorithm, frame_type:%d \n", p_single_frame->frame_type);
    }

    ImageFrame *p_ir_frame = &p_cam_frame->ir_frame;
    if(p_ir_frame->is_valid())
    {
        CAM_SINGLE_FRAME_T *p_single_frame = &p_joint_frame->p_frame[p_joint_frame->frame_cnt];

        p_single_frame->frame_no   = frame_index;
        p_single_frame->timestamp  = steady_timestamp;
        p_single_frame->frame_type = FRAME_TYPE_E::FRAME_IR;
        p_single_frame->pixel_format = ALGO_PIXEL_FORMAT_E::ALGO_PIXEL_FORMAT_GRAY_8;
        p_single_frame->width      = p_ir_frame->width;
        p_single_frame->height     = p_ir_frame->height;
        p_single_frame->data_len   = p_ir_frame->p_data_buf.size();
        p_single_frame->p_data     = p_ir_frame->p_data_buf.data();

        p_joint_frame->frame_cnt++;
        // AlgoInfoLog("Push ir frame to algorithm, frame_type:%d \n", p_single_frame->frame_type);
    }
    
    DEVICE_EXIT_FUNCTION(convert_to_joint_frame_to_algo, true);
    return WRAPPER_RET_OK;
}

void AlgorithmWrapper::result_func(uint64_t timestamp, const char *p_proc_result, uint32_t result_len)
{
    if(result_len <= 0)
    {
        AlgoWarnLog("Received data[length:%d] of the algorithm has error happened\n", result_len);
        return;
    }
    if(result_len > MAX_AI_RESULT_LENGTH)
    {
        AlgoWarnLog("Truncate length=%d the result to buffer length=%d\n", result_len, MAX_AI_RESULT_LENGTH);
        result_len = MAX_AI_RESULT_LENGTH;
    }

    // DeviceHexDump((uint8_t *)p_proc_result, std::min(result_len, (uint32_t)256), "Raw Result\n");
    AlgoResultFrame *p_result_node  = p_result_queue_->p_buf_in_[0];
    p_result_node->result_received_timestamp = __MY_MONO_TIMESTAMP__;

    p_result_node->time_sync_enbaled = 0;
    p_result_node->steady_timestamp  = timestamp;
    p_result_node->local_timestamp   = 0;
    p_timstamp_queue_->lock();
    while(p_timstamp_queue_->peek())
    {
        if(p_timstamp_queue_->p_buf_peek_->steady_timestamp == timestamp)
        {
            p_result_node->frame_index        = p_timstamp_queue_->p_buf_peek_->frame_index;
            p_result_node->time_sync_enbaled  = p_timstamp_queue_->p_buf_peek_->time_sync_enbaled;
            p_result_node->local_timestamp    = p_timstamp_queue_->p_buf_peek_->local_timestamp;
            // AlgoDebugLog("Received algo result timestamp=%lu, frame_index=%u \n", timestamp, p_result_node->frame_index );
            break;
        }
    }
    p_timstamp_queue_->unlock();
    // AlgoInfoLog("Received algo result length=%d, timestamp:%lu, local:%lu\n", result_len, p_result_node->steady_timestamp, p_result_node->local_timestamp);

    memcpy(p_result_node->content, p_proc_result, result_len);
    p_result_node->content_len = result_len;
    p_result_queue_->push(&p_result_queue_->p_buf_in_[0]);
    std::unique_lock<std::mutex> lock(sync_mutex_);
    sync_flag_.notify_one();
}

ALGO_WRAPPER_RET_E AlgorithmWrapper::push_cam_frame_to_algo(CameraFrame *p_cam_frame)
{
    bool push_to_alg_lib_flag = true;
    if((!algo_func_.is_func_ok()) || (!algo_func_.p_push_frame_func_))
    {
        // AlgoWarnLog("The alg initialization is failed\n");
        push_to_alg_lib_flag = false;
    }
    if(!algo_start_stop_flag_)
    {
        // AlgoWarnLog("The alg is stopped\n");
        push_to_alg_lib_flag = false;
    }
    else
    {
        push_to_alg_lib_flag = true;
    }

    if(push_to_alg_lib_flag)
    {
        CAM_JOINT_FRAME_T joint_frame;
        memset(&joint_frame, 0x00, sizeof(joint_frame));
        joint_frame.p_frame = new CAM_SINGLE_FRAME_T[10];
        ALGO_RET_E push_to_alg_ret = ALGO_RET_OK;

        if (active_mode_ == ALGO_CONTINUOUS_RUN_MODE || active_mode_ == ALGO_SINGLE_REPORT_MODE)
        {
            if(WRAPPER_RET_OK == convert_to_joint_frame_to_algo(p_cam_frame, &joint_frame))
            {
                //AlgoWarnLog("Push frame cnt=%d to algo in Continuous Mode\n", joint_frame.frame_cnt);
                push_to_alg_ret = algo_func_.p_push_frame_func_( &joint_frame );
                if(push_to_alg_ret != ALGO_RET_OK)
                {
                    AlgoWarnLog("Push frame to alg library failed in Continuous Mode, errno=%d\n", push_to_alg_ret);
                }
            }
        }
        else if (active_mode_ == ALGO_SINGLE_RUN_MODE)
        {
            uint8_t signal_arrived = false;
            {
                std::unique_lock<std::mutex> lock(slave_trigger_.lock);
                if(slave_trigger_.signal.load(std::memory_order_acquire))
                {
                    slave_trigger_.signal.store(false, std::memory_order_release);
                    uint64_t passed_ms = __MY_MONO_TIMESTAMP__ - slave_trigger_.timestamp;
                    if(passed_ms <= slave_trigger_.signal_timeout_th)
                    {
                        signal_arrived = true;
                    }
                    else
                    {
                        AlgoWarnLog("It's timeout:%lu to handle the trigger signal, ignore it\n", passed_ms);
                    }
                }
            }
            if(signal_arrived)
            {
                if(WRAPPER_RET_OK == convert_to_joint_frame_to_algo(p_cam_frame, &joint_frame))
                {
                    //AlgoWarnLog("Push frame cnt=%d to algo in trigger mode\n", joint_frame.frame_cnt);
                    push_to_alg_ret = algo_func_.p_push_frame_func_( &joint_frame );
                    if(push_to_alg_ret != ALGO_RET_OK)
                    {
                        AlgoWarnLog("Push frame to alg library failed in Passive Mode, errno=%d\n", push_to_alg_ret);
                    } 
                }
            }
        }
        delete [] joint_frame.p_frame;
        if(push_to_alg_ret != ALGO_RET_OK)
        {
            return WRAPPER_RET_ERR;
        }
        else
        {
            return WRAPPER_RET_OK;
        }
    }
    else
    {
        /*Clear buffered frame*/
        p_wait_sync_queue_->clear_queue();
        slave_trigger_.signal.store(false, std::memory_order_release);
    }
    return WRAPPER_RET_OK;
}

ALGO_WRAPPER_RET_E AlgorithmWrapper::get_frame_result(AlgoCombinedFrame **p_combined_frame, int32_t timeout_ms)
{
    (*p_combined_frame) = NULL;
    if(timeout_ms < 0)
    {
        if(p_finish_queue_->is_empty() && p_finish_queue_->p_buf_out_[0]->p_result->content_len> 0)
        {
            (*p_combined_frame) = p_finish_queue_->p_buf_out_[0];
            return WRAPPER_RET_OK;
        }
        else if (!p_finish_queue_->is_empty())
        {
            p_finish_queue_->pop();
            (*p_combined_frame) = p_finish_queue_->p_buf_out_[0];
            return WRAPPER_RET_OK;
        }
        return WRAPPER_RET_ERR;
    }
    std::unique_lock<std::mutex>  read_out_buffer_lock(finish_mutex_);
    if(p_finish_queue_->is_empty())
    {
        if (timeout_ms > 0)
        {
            if(finish_flag_.wait_for(read_out_buffer_lock, std::chrono::milliseconds(timeout_ms)) == std::cv_status::timeout)
            {
                //Wait new result timeout
            }
        }
        else
        {
            finish_flag_.wait(read_out_buffer_lock); //Keep waiting
        }

        if(p_finish_queue_->is_empty())
        {
            return WRAPPER_RET_ERR;//error wait
        }
    }
    p_finish_queue_->pop();
    (*p_combined_frame) = p_finish_queue_->p_buf_out_[0];
    return WRAPPER_RET_OK;
}

ALGO_WRAPPER_RET_E AlgorithmWrapper::initialized_ok(void)
{
    if((!algo_func_.is_func_ok()))
    {
        return WRAPPER_NOT_FOUND_ALGO;
    }
    return WRAPPER_RET_OK;
}

void AlgorithmWrapper::start_algo_thread(void)
{
    std::thread algo_result_thread(&AlgorithmWrapper::process_algo_result_thread, this, (void *)NULL);
    pthread_setname_np(algo_result_thread.native_handle(), "AI_Out");
    algo_result_thread.detach();
}

AlgoFrameResult AlgorithmWrapper::data_sync(void)
{
    AlgoFrameResult sync_result = ALGO_FRAME_NONE;
#if 0    
    AlgoSyncResult sync_result = ALGO_SYNC_OK;

    p_result_queue_->pop();
    if (!p_wait_sync_queue_->is_empty())
    {
        if ((0 == algo_sync_flag_))
        {
            p_wait_sync_queue_->pop();
            sync_result = ALGO_SYNC_OK;
            return sync_result;
        }

        p_wait_sync_queue_->pop();
    SYNC_CHECK:
        AlgoResultFrame *p_result_node  = p_result_queue_->p_buf_out_[0];
        AlgoCombinedFrame *p_image_node = p_wait_sync_queue_->p_buf_out_[0];
        uint64_t result_frame_timestamp = p_result_node->steady_timestamp;
        uint64_t origin_frame_timestamp = 
                                    (uint64_t)p_image_node->p_af_frame->p_origin_frame->p_tof_frame_->head.v4l2_tv.tv_sec*1000 
                                        + p_image_node->p_af_frame->p_origin_frame->p_tof_frame_->head.v4l2_tv.tv_usec / 1000;
        if (result_frame_timestamp > origin_frame_timestamp)
        {
            AlgoWarnLog("Result frame timestamp=%lu is bigger than wait sync frame timestamp=%lu\n", 
                            result_frame_timestamp, origin_frame_timestamp);
            if (!p_wait_sync_queue_->is_empty())
            {
                p_wait_sync_queue_->pop();
            }
            else
            {
                AlgoWarnLog("The sync frame queue is empty, exit\n");
                sync_result = ALGO_SYNC_FAILED;
                return sync_result;
            }
            goto SYNC_CHECK;
        }
        else if (result_frame_timestamp < origin_frame_timestamp)
        {
            AlgoWarnLog("Result frame timestamp=%lu is too late, the min wait sync frame timestamp=%lu\n", result_frame_timestamp, origin_frame_timestamp);
            sync_result = ALGO_SYNC_FAILED;
        }
        else if (result_frame_timestamp == origin_frame_timestamp)
        {
            AlgoWarnLog("Result frame timestamp=%lu is right with wait sync frame timestamp=%lu\n", result_frame_timestamp, origin_frame_timestamp);
            sync_result = ALGO_SYNC_OK;
        }
    }
    else
    {
        AlgoWarnLog("The wait sync frame queue is empty\n");
        sync_result = ALGO_SYNC_FAILED;
    }
#endif    
    return sync_result;
}

ALGO_WRAPPER_RET_E AlgorithmWrapper::process_result_with_sync(void)
{
    ALGO_WRAPPER_RET_E ret = WRAPPER_RET_ERR;
    {
        std::unique_lock<std::mutex> lock(sync_mutex_);
        sync_flag_.wait_for(lock, std::chrono::milliseconds(33), [&](){return (!p_result_queue_->is_empty());});
    }

    while (!p_result_queue_->is_empty())
    {
        AlgoFrameResult sync_result = data_sync();
        switch (sync_result)
        {
        case ALGO_FRAME_CAMERA_AND_RESULT:
            {
                AlgoResultFrame **p_result_node = &p_result_queue_->p_buf_out_[0];
                AlgoCombinedFrame **p_wait_sync_node = &p_wait_sync_queue_->p_buf_out_[0];
                AlgoCombinedFrame **p_finish_node = &p_finish_queue_->p_buf_in_[0];
                node_swap(p_wait_sync_node, p_finish_node);
                node_swap(&((*p_finish_node)->p_result), p_result_node);
                p_finish_queue_->push(p_finish_node);
            }
            break;
        
        default:
            break;
        }
        ret = WRAPPER_RET_OK;
        std::unique_lock<std::mutex> lock(finish_mutex_);
        finish_flag_.notify_one();
    }
    return ret;
}

ALGO_WRAPPER_RET_E AlgorithmWrapper::process_result_without_sync(void)
{
    ALGO_WRAPPER_RET_E ret = WRAPPER_RET_ERR;
    {
        std::unique_lock<std::mutex> lock(sync_mutex_);
        // sync_flag_.wait_for(lock, std::chrono::milliseconds(33), [&](){return (!p_wait_sync_queue_->is_empty()) || (!p_result_queue_->is_empty());});
        sync_flag_.wait_for(lock, std::chrono::milliseconds(33));
    }

    while (!p_wait_sync_queue_->is_empty() || (!p_result_queue_->is_empty()))
    {
        AlgoFrameResult frame_result = ALGO_FRAME_NONE;
        if((!p_wait_sync_queue_->is_empty()) && (!p_result_queue_->is_empty()))
        {
            p_wait_sync_queue_->pop();
            p_result_queue_->pop();
            frame_result = ALGO_FRAME_CAMERA_AND_RESULT;
        }
        else if (!p_wait_sync_queue_->is_empty())
        {
            p_wait_sync_queue_->pop();
            frame_result = ALGO_FRAME_ONLY_CAMERA;
        }
        else if (!p_result_queue_->is_empty())
        {
            p_result_queue_->pop();
            frame_result = ALGO_FRAME_ONLY_RESULT;
        }
        switch (frame_result)
        {
        case ALGO_FRAME_CAMERA_AND_RESULT:
            {
                node_swap(&p_wait_sync_queue_->p_buf_out_[0], &p_finish_queue_->p_buf_in_[0]);
                node_swap(&(p_finish_queue_->p_buf_in_[0]->p_result), &p_result_queue_->p_buf_out_[0]);
                p_finish_queue_->p_buf_in_[0]->frame_result = frame_result;
            }
            break;
        case ALGO_FRAME_ONLY_CAMERA:
            {
                node_swap(&p_wait_sync_queue_->p_buf_out_[0], &p_finish_queue_->p_buf_in_[0]);
                p_finish_queue_->p_buf_in_[0]->p_result->content_len = 0;
                p_finish_queue_->p_buf_in_[0]->frame_result = frame_result;
            }
            break;
        case ALGO_FRAME_ONLY_RESULT:
            {
                node_swap(&(p_finish_queue_->p_buf_in_[0]->p_result), &p_result_queue_->p_buf_out_[0]);
                p_finish_queue_->p_buf_in_[0]->frame_result = frame_result;
            }
            break;
        default:
            break;
        }
        ret = WRAPPER_RET_OK;
        if(frame_result != ALGO_FRAME_NONE)
        {
            if(p_result_func_)
            {
                *(p_latest_algo_result_[0]->p_result) = *(p_finish_queue_->p_buf_in_[0]->p_result);
                if( active_mode_ != ALGO_SINGLE_REPORT_MODE)
                {
                    p_result_func_(p_finish_queue_->p_buf_in_[0]);
                }
            }
            else
            {
                p_finish_queue_->push(&p_finish_queue_->p_buf_in_[0]);
                std::unique_lock<std::mutex> lock(finish_mutex_);
                finish_flag_.notify_one();
            }
        }
    }

    if( active_mode_ == ALGO_SINGLE_REPORT_MODE)
    {
        uint8_t signal_arrived = false;
        {
            std::unique_lock<std::mutex> lock(slave_trigger_.lock);
            if(slave_trigger_.signal.load(std::memory_order_acquire))
            {
                slave_trigger_.signal.store(false, std::memory_order_release);
                uint64_t passed_ms = __MY_MONO_TIMESTAMP__ - slave_trigger_.timestamp;
                if(passed_ms <= slave_trigger_.signal_timeout_th)
                {
                    signal_arrived = true;
                }
                else
                {
                    AlgoWarnLog("It's timeout:%lu to handle the trigger signal, ignore it\n", passed_ms);
                }
            }
        }
        if(signal_arrived)
        {
            if(p_latest_algo_result_[0]->p_result->result_received_timestamp)
            {
                if(p_result_func_)
                {
                    AlgoInfoLog("Send the latest result [timestamp:%lu] to the server\n", 
                                    p_latest_algo_result_[0]->p_result->steady_timestamp);
                    *(p_latest_algo_result_[1]->p_result) = *(p_latest_algo_result_[0]->p_result);
                    p_latest_algo_result_[1]->frame_result = ALGO_FRAME_ONLY_RESULT;

                    p_result_func_(p_latest_algo_result_[1]);
                }
            }
            else
            {
                AlgoWarnLog("There is not a valid result so far\n");
            }
        }
    }
    return ret;
}

ALGO_WRAPPER_RET_E AlgorithmWrapper::process_result(void)
{
    if(data_sync_flag_)
    {
        return process_result_with_sync();
    }
    else
    {
        return process_result_without_sync();
    }
    return WRAPPER_RET_ERR;
}

#define ALG_FPS_CAL_PERIOD_CNT                                  30
void AlgorithmWrapper::process_algo_result_thread(void *p_arg)
{
    AlgoInfoLog("The thread ID = %ld, cpu_nr = scheduler\n", gettidv1());
    uint8_t frame_cnt = 0;
    uint64_t last_Nframes_time = __MY_MONO_TIMESTAMP__;

    while (1)
    {
        if(WRAPPER_RET_OK == process_result())
        {
            uint64_t current_steady_time = __MY_MONO_TIMESTAMP__;
            uint64_t delta_time_ms = current_steady_time - last_Nframes_time; 
            if (++frame_cnt >= ALG_FPS_CAL_PERIOD_CNT || (delta_time_ms>=1500))
            {
                double frame_instant_fps = frame_cnt * 1000.0 / (delta_time_ms*1.0 + 0.00000001); 
                AlgoInfoLog("Process algo result in time:%lu, D:%lu, FPS:%.3f\n", 
                            current_steady_time, delta_time_ms, frame_instant_fps);
                last_Nframes_time = current_steady_time;
                frame_cnt = 0;
            }
        }
    }
}
