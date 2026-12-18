#pragma once

#include "algo_wrapper.h"
#include "device_config.h"

#include "algo_wrapper.h"
#include "cam_source.h"
#include "misc/misc_func.h"

struct DeviceRuntimeStatus;
class DeviceBridge
{
public:
    DeviceBridge(
                std::shared_ptr<CameraSource> p_camera_handle, 
                std::shared_ptr<AlgorithmWrapper> p_algo_handle, 
                std::shared_ptr<DeviceConfig> p_device_config
                );
    ~DeviceBridge();

    std::shared_ptr<CameraSource> p_camera_handle_   = NULL;
    std::shared_ptr<AlgorithmWrapper> p_algo_handle_ = NULL; 
    std::shared_ptr<DeviceConfig> p_device_config_   = NULL;

public:
    int32_t set_ai_input_image_type(AlgoInputFrameType data_type, uint8_t enable);
    int32_t get_ai_input_image_type(AlgoInputFrameType data_type, uint8_t *p_enable);

    int32_t get_ai_work_mode(AlgoWorkMode *mode);
    int32_t set_ai_work_mode(AlgoWorkMode mode);

    int32_t start_ai();
    int32_t stop_ai();
};