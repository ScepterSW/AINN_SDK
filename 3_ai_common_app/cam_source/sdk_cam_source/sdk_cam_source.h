#pragma once
#include <memory>
#include <mutex>
#include <condition_variable>

#include "cam_source.h"
#include "Scepter_api.h"
#include "device_log.h"
#include "ring_queue.h"


class SensorHotPlugManager {
public:
	SensorHotPlugManager() {}
	~SensorHotPlugManager() {}

	static void HotPlugStateCallback(const ScDeviceInfo* pInfo, int status, void* contex)
	{
		SensorHotPlugManager* sen = (SensorHotPlugManager*)contex;
		if (sen)
		{
			sen->HandleCallback(pInfo, status);
		}
	}

	int32_t registCallback()
	{
		return scSetHotPlugStatusCallback(HotPlugStateCallback, this);
	}
	void get_remove_list( std::deque<ScDeviceInfo> &remove_list)
    {
        std::unique_lock<std::mutex> lock(list_lock_);
        remove_list = remove_list_;
        remove_list_.clear();
    }
	void HandleCallback(const ScDeviceInfo* pInfo, int32_t status)
	{
		if (status == 0) //add
		{
			//
		}
		else //remove
		{
			CamWarnLog("The device is <Removed>, deviceInfo <serialNumber>: %s, <ip>: %s , <status>:%d ", pInfo->serialNumber, pInfo->ip, pInfo->status);
            std::unique_lock<std::mutex> lock(list_lock_);
            remove_list_.push_back(*pInfo);
		}
	}
private:
    std::mutex list_lock_;
    std::deque<ScDeviceInfo> remove_list_;
};

class OutCameraFrame
{
public:
    OutCameraFrame()
    {
        p_out_frame_ = new CameraFrame;
        p_frame_buffer_ = new CameraFrame;
    }
    ~OutCameraFrame()
    {
        delete p_out_frame_;
        delete p_frame_buffer_;
    }
    std::mutex out_lock_;
    std::condition_variable out_cond_;
    uint8_t out_flag_ = 0;
    CameraFrame *p_out_frame_ = NULL;

    CameraFrame *p_frame_buffer_ = NULL;
};

class SDKCameraSource: public CameraSource
{
public:
    SDKCameraSource();
    ~SDKCameraSource();

    virtual int32_t init(std::string &camera_ip);
    virtual int32_t start();
    virtual int32_t stop();
    virtual int32_t set_work_mode(int32_t mode);
    virtual int32_t set_frame_rate(int32_t rate);
    virtual int32_t set_rgb_resolution(int32_t w, int32_t h);
    virtual int32_t get_tof_intrinsic(CameraIntrinsicParameters *p_intrinsic);
    virtual int32_t get_rgb_intrinsic(CameraIntrinsicParameters *p_intrinsic);

    virtual int32_t trigger_frame();
    virtual int32_t get_state(uint8_t *p_state);
    virtual int32_t get_frame(CameraFrame **p_frame, uint32_t timeout_ms);
private:
    int32_t open_camera(void);
    int32_t close_camera(void);
    int32_t check_camera_status(void);
    int32_t capture_data_thread(void);
    int32_t capture_camera_data(ScFrameReady &frameReady);
    void fill_out_frame();
    void fill_out_frame_head(CameraFrame *p_out_frame, ScFrame *p_Frame);
    void send_trigger_signal();
    int32_t update_irt(void);

private:
    OutCameraFrame out_frame_;
    uint16_t camera_tof_width_  = 640;
    uint16_t camera_tof_height_ = 480;
    uint16_t camera_rgb_width_  = 0;
    uint16_t camera_rgb_height_ = 0;
	ScSensorIntrinsicParameters camera_tof_intrin_;
    ScSensorIntrinsicParameters camera_rgb_intrin_;
    ScSensorExtrinsicParameters camera_extrin_;
    ScWorkMode camera_work_mode_;
    int32_t    camera_frame_rate_ = -1;

    SensorHotPlugManager cam_hotplug_man_;
    uint8_t  is_cam_opened_ = false;
    std::string cam_ip_;
    std::mutex cam_dev_lock_;
	ScDeviceHandle cam_dev_handle_ = NULL;

    std::thread capture_thread_handle_;
    uint8_t  is_init_ = false;

    std::mutex trigger_frame_lock_;
    uint32_t   trigger_frame_times_ = 0;
    uint64_t   last_frame_timestamp_ = 0;
};

