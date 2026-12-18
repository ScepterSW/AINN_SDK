#include <fcntl.h>
#include <termios.h>

#include <string>
#include <memory>
#include <fstream>
#include <sstream>

#include "device_bridge.h"

DeviceBridge::DeviceBridge(
                            std::shared_ptr<CameraSource> p_camera_handle, 
                            std::shared_ptr<AlgorithmWrapper> p_algo_handle, 
                            std::shared_ptr<DeviceConfig> p_device_config
                          )
: 
    p_camera_handle_(p_camera_handle), 
    p_algo_handle_(p_algo_handle), 
    p_device_config_(p_device_config)
{   
    AlgoWorkMode mode;
    p_device_config_->get_ai_work_mode(&mode);
    p_algo_handle_->set_work_mode(mode);

    uint8_t ai_state = 0;
    p_device_config_->get_ai_state(&ai_state);
    if (ai_state)
    {
        p_algo_handle_->start();
    }
    else
    {
        p_algo_handle_->stop();
    }
    
}

DeviceBridge::~DeviceBridge()
{
    //
}

int32_t DeviceBridge::set_ai_input_image_type(AlgoInputFrameType data_type, uint8_t enable)
{
    if(p_device_config_->set_ai_spec_data_enabled_state(data_type, enable) != RET_OK)
    {
        return WRAPPER_RET_ERR;
    }
    return WRAPPER_RET_OK;
}

int32_t DeviceBridge::get_ai_input_image_type(AlgoInputFrameType data_type, uint8_t *p_enable)
{
    int32_t ret = WRAPPER_RET_OK;
    uint8_t enable = 0;
    if(p_device_config_->get_ai_spec_data_enabled_state(data_type, enable) != RET_OK)
    {
        return WRAPPER_RET_ERR;
    }
    *p_enable = enable;
    return ret;
}

int32_t DeviceBridge::get_ai_work_mode(AlgoWorkMode *mode)
{
    if(p_device_config_->get_ai_work_mode(mode) != RET_OK)
    {
        return WRAPPER_RET_ERR;
    }
    return WRAPPER_RET_OK;
}

int32_t DeviceBridge::set_ai_work_mode(AlgoWorkMode mode)
{
    if(p_device_config_->set_ai_work_mode(mode) != RET_OK)
    {
        return WRAPPER_RET_ERR;
    }
    p_algo_handle_->set_work_mode(mode);
    return WRAPPER_RET_OK;
}

int32_t DeviceBridge::start_ai()
{
    if(p_algo_handle_->start() != ALGO_RET_OK)
    {
        return WRAPPER_RET_ERR;
    }
    if(p_device_config_->start_ai() != RET_OK)
    {
        return WRAPPER_RET_ERR;
    }
    return WRAPPER_RET_OK;
}

int32_t DeviceBridge::stop_ai()
{
    if(p_algo_handle_->stop() != ALGO_RET_OK)
    {
        return WRAPPER_RET_ERR;
    }
    if(p_device_config_->stop_ai() != RET_OK)
    {
        return WRAPPER_RET_ERR;
    }
    return WRAPPER_RET_OK;
}
