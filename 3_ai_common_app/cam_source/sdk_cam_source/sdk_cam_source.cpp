#include <stdint.h>
#include "sdk_cam_source.h"
#include "Scepter_api.h"
#include "device_log.h"
#include "misc_func.h"

SDKCameraSource::SDKCameraSource()
{
	//
}

SDKCameraSource::~SDKCameraSource()
{
	//
}

int32_t SDKCameraSource::init(std::string &camera_ip)
{
	if(is_init_)
	{
		CamWarnLog("The camera has been initialized");
		return RET_OK;
	}
	capture_thread_handle_ = std::thread(&SDKCameraSource::capture_data_thread, this);
	capture_thread_handle_.detach();
	is_init_ = true;
	return RET_OK;
}

int32_t SDKCameraSource::start()
{
	if(!is_cam_opened_)
	{
		CamWarnLog("The camera is not opened");
		return RET_ERROR;
	}
#if __SCEPTER_SDK_CAMERA_SUPPORT__
	ScStatus status = scStartStream(cam_dev_handle_);
	if (status == ScStatus::SC_OK)
	{
		CamInfoLog("[scStartStream] successful");
	}
	else
	{
		CamInfoLog("[scStartStream] failed, ScStatus:%d", status);
		return RET_ERROR;
	}
#endif
	return RET_OK;
}

int32_t SDKCameraSource::stop() 
{
	if(!is_cam_opened_)
	{
		CamWarnLog("The camera is not opened");
		return RET_ERROR;
	}
#if __SCEPTER_SDK_CAMERA_SUPPORT__
	ScStatus status = scStopStream(cam_dev_handle_);
	if (status == ScStatus::SC_OK)
	{
		CamInfoLog("[scStopStream] successful");
	}
	else
	{
		CamInfoLog("[scStopStream] failed, ScStatus:%d", status);
		return RET_ERROR;
	}
#endif
	return RET_OK;
}

int32_t SDKCameraSource::get_state(uint8_t *p_state)
{
	*p_state = is_cam_opened_;
	return RET_OK;
}

int32_t SDKCameraSource::set_work_mode(int32_t mode)
{
	return RET_OK;
}

int32_t SDKCameraSource::set_frame_rate(int32_t rate)
{
#if __SCEPTER_SDK_CAMERA_SUPPORT__	
	CamInfoLog("[scSetFrameRate] rate:%d", rate);
	if(rate <= 0)
	{
		rate = camera_frame_rate_;
		CamInfoLog("Change rate value to the default value%d", rate);
	}
	ScStatus status = scSetFrameRate(cam_dev_handle_, rate);
	if (status == ScStatus::SC_OK)
	{
		CamInfoLog("[scSetFrameRate] successful");
	}
	else
	{
		CamInfoLog("[scSetFrameRate] failed, ScStatus:%d", status);
		return RET_ERROR;
	}
#endif
	return RET_OK;
}

int32_t SDKCameraSource::set_rgb_resolution(int32_t w, int32_t h)
{
#if __SCEPTER_SDK_CAMERA_SUPPORT__	
	CamInfoLog("[scSetColorResolution] w:%d h:%d", w, h);
	ScStatus status = scSetColorResolution(cam_dev_handle_, w, h);
	if (status == ScStatus::SC_OK)
	{
		camera_rgb_width_  = w;
		camera_rgb_height_ = h;
		CamInfoLog("[scSetColorResolution] successful");
		update_irt();

	}
	else
	{
		CamInfoLog("[scSetColorResolution] failed, ScStatus:%d", status);
		return RET_ERROR;
	}
#endif
	return RET_OK;
}

int32_t SDKCameraSource::get_tof_intrinsic(CameraIntrinsicParameters *p_intrinsic)
{
	memset(p_intrinsic, 0x00, sizeof(CameraIntrinsicParameters));
	if(!camera_tof_width_ || !camera_tof_height_)
	{
		CamInfoLog("The camera is not connected");
		return RET_ERROR;
	}
	uint16_t target_width  =  640;
	uint16_t target_height =  480;
	double zoom_x = float(camera_tof_width_)  / target_width;
	double zoom_y = float(camera_tof_height_) / target_height;

	p_intrinsic->fx = camera_tof_intrin_.fx / zoom_x;   //!< Focal length x (pixel).
    p_intrinsic->fy = camera_tof_intrin_.fy / zoom_y;   //!< Focal length y (pixel).
    p_intrinsic->cx = camera_tof_intrin_.cx / zoom_x;   //!< Principal point x (pixel).
    p_intrinsic->cy = camera_tof_intrin_.cy / zoom_y;   //!< Principal point y (pixel).
    p_intrinsic->k1 = camera_tof_intrin_.k1;   //!< Radial distortion coefficient, 1st-order.
    p_intrinsic->k2 = camera_tof_intrin_.k2;   //!< Radial distortion coefficient, 2nd-order.
    p_intrinsic->p1 = camera_tof_intrin_.p1;   //!< Tangential distortion coefficient.
    p_intrinsic->p2 = camera_tof_intrin_.p2;   //!< Tangential distortion coefficient.
    p_intrinsic->k3 = camera_tof_intrin_.k3;   //!< Radial distortion coefficient, 3rd-order.
    p_intrinsic->k4 = camera_tof_intrin_.k4;   //!< Radial distortion coefficient, 4st-order.
    p_intrinsic->k5 = camera_tof_intrin_.k5;   //!< Radial distortion coefficient, 5nd-order.
    p_intrinsic->k6 = camera_tof_intrin_.k6;   //!< Radial distortion coefficient, 6rd-order.
	return RET_OK;
}

int32_t SDKCameraSource::get_rgb_intrinsic(CameraIntrinsicParameters *p_intrinsic)
{
	memset(p_intrinsic, 0x00, sizeof(CameraIntrinsicParameters));
	if(!camera_rgb_width_ || !camera_rgb_height_)
	{
		CamInfoLog("The camera is not connected");
		return RET_ERROR;
	}
	uint16_t target_width  =  640;
	uint16_t target_height =  480;
	double zoom_x = float(camera_rgb_width_) / target_width;
	double zoom_y = float(camera_rgb_height_) / target_height;

	p_intrinsic->fx = camera_rgb_intrin_.fx / zoom_x;   //!< Focal length x (pixel).
    p_intrinsic->fy = camera_rgb_intrin_.fy / zoom_y;   //!< Focal length y (pixel).
    p_intrinsic->cx = camera_rgb_intrin_.cx / zoom_x;   //!< Principal point x (pixel).
    p_intrinsic->cy = camera_rgb_intrin_.cy / zoom_y;   //!< Principal point y (pixel).
    p_intrinsic->k1 = camera_rgb_intrin_.k1;   //!< Radial distortion coefficient, 1st-order.
    p_intrinsic->k2 = camera_rgb_intrin_.k2;   //!< Radial distortion coefficient, 2nd-order.
    p_intrinsic->p1 = camera_rgb_intrin_.p1;   //!< Tangential distortion coefficient.
    p_intrinsic->p2 = camera_rgb_intrin_.p2;   //!< Tangential distortion coefficient.
    p_intrinsic->k3 = camera_rgb_intrin_.k3;   //!< Radial distortion coefficient, 3rd-order.
    p_intrinsic->k4 = camera_rgb_intrin_.k4;   //!< Radial distortion coefficient, 4st-order.
    p_intrinsic->k5 = camera_rgb_intrin_.k5;   //!< Radial distortion coefficient, 5nd-order.
    p_intrinsic->k6 = camera_rgb_intrin_.k6;   //!< Radial distortion coefficient, 6rd-order.
	return RET_OK;
}
	
int32_t SDKCameraSource::trigger_frame()
{
#if __SCEPTER_SDK_CAMERA_SUPPORT__	
	{
		std::unique_lock<std::mutex> lock(trigger_frame_lock_);
		trigger_frame_times_ ++;
	}
	if(__MY_MONO_TIMESTAMP__ - last_frame_timestamp_ > 2000)
	{
		CamInfoLog("The camera frame has been lost %lums, trigger it directly", (__MY_MONO_TIMESTAMP__ - last_frame_timestamp_));
		send_trigger_signal();
	}
#endif
	return RET_OK;
}

int32_t SDKCameraSource::get_frame(CameraFrame **p_frame, uint32_t timeout_ms)
{
	std::unique_lock<std::mutex> lock(out_frame_.out_lock_);
	if(out_frame_.out_flag_)
	{
		node_swap(p_frame , &out_frame_.p_out_frame_);
	}
	else
	{
		if (timeout_ms)
		{
			if(out_frame_.out_cond_.wait_for(lock, std::chrono::milliseconds(timeout_ms)) == std::cv_status::timeout)
			{
				return RET_ERROR;
			}
		}
		else
		{
			out_frame_.out_cond_.wait(lock);
		}
		if(!out_frame_.out_flag_)
		{
			return RET_ERROR;
		}
		node_swap(p_frame, &out_frame_.p_out_frame_);
	}
	out_frame_.out_flag_ = false;
	return RET_OK;
}

int32_t SDKCameraSource::open_camera(void)
{
#if __SCEPTER_SDK_CAMERA_SUPPORT__	
	ScStatus status = SC_OTHERS;
	uint32_t deviceCount = 0;
	ScDeviceInfo* pDeviceListInfo = NULL;

	status = scGetDeviceCount(&deviceCount, 3000);
	if (status == ScStatus::SC_OK)
	{
		CamInfoLog("[scGetDeviceCount] successful, ScStatus:%d. The device count is %d", status, deviceCount);
	}
	else
	{
		CamInfoLog("[scGetDeviceCount] failed, ScStatus:%d", status);
		return RET_ERROR;
	}
	if (0 == deviceCount)
	{
		CamWarnLog("[scGetDeviceCount] scans for 3000ms and then returns the device count is 0. Make sure the device is on the network before running the samples.");
		return RET_ERROR;
	}
	CamWarnLog("[scGetDeviceCount] scans for 3000ms and then returns the device count is %d", deviceCount);

	pDeviceListInfo = new ScDeviceInfo[deviceCount];
	status = scGetDeviceInfoList(deviceCount, pDeviceListInfo);
	if (status == ScStatus::SC_OK)
	{
		CamInfoLog("[scGetDeviceInfoList] successful");
	}
	else
	{
		CamWarnLog("[scGetDeviceInfoList] failed, ScStatus:%d", status);
		return RET_ERROR;
	}
	uint8_t expect_dev_online_flag = false;
	for(uint32_t i=0; i<deviceCount; i++)
	{
		CamInfoLog("The index:%d deviceInfo, <serialNumber>:%s, <ip>:%s, <status>:%d", i, pDeviceListInfo[i].serialNumber, pDeviceListInfo[i].ip, pDeviceListInfo[0].status);
		cam_ip_ = std::string(pDeviceListInfo[i].ip);
		CamWarnLog("Target camera found");
		expect_dev_online_flag = true;
		break;
	}
	delete[] pDeviceListInfo;	pDeviceListInfo = NULL;

	if(!expect_dev_online_flag)
	{
		CamWarnLog("Target camera not online");
		return RET_ERROR;
	}
	status = scOpenDeviceByIP(cam_ip_.c_str(), &cam_dev_handle_);
	if (status == ScStatus::SC_OK)
	{
		CamInfoLog("[scOpenDeviceByIP] successfulful");
	}
	else
	{
		CamWarnLog("[scOpenDeviceByIP] failed, ScStatus:%d", status);
		return RET_ERROR;
	}

	bool tf_depth2color_enable = true;
	status = scSetTransformDepthImgToColorSensorEnabled(cam_dev_handle_, tf_depth2color_enable);
	if (status == ScStatus::SC_OK)
	{
		CamInfoLog("[scSetTransformDepthImgToColorSensorEnabled] tof successful");
	}
	else
	{
		CamInfoLog("[scSetTransformDepthImgToColorSensorEnabled] tof failed, ScStatus:%d", status);
		close_camera();
		return RET_ERROR;
	}
	
	status = scSetColorPixelFormat(cam_dev_handle_, SC_PIXEL_FORMAT_RGB_888_JPEG);
	if (status == ScStatus::SC_OK)
	{
		CamInfoLog("[scSetColorPixelFormat] tof successful");
	}
	else
	{
		CamInfoLog("[scSetColorPixelFormat] tof failed, ScStatus:%d", status);
		close_camera();
		return RET_ERROR;
	}
	
	if(set_rgb_resolution(640, 480) == RET_ERROR)
	{
		close_camera();
		return RET_ERROR;
	}
	status = scGetWorkMode(cam_dev_handle_, &camera_work_mode_);
	if (status == ScStatus::SC_OK)
	{
		CamInfoLog("[scGetWorkMode] successful, ScStatus:%d", status);
	}
	else
	{
		CamWarnLog("[scGetWorkMode] failed, ScStatus:%d", status);
		close_camera();
		return RET_ERROR;
	}
	
	status = scGetFrameRate(cam_dev_handle_, &camera_frame_rate_);
	if (status == ScStatus::SC_OK)
	{
		CamInfoLog("[scGetFrameRate] successful, ScStatus:%d", status);
	}
	else
	{
		CamWarnLog("[scGetFrameRate] failed, ScStatus:%d", status);
		close_camera();
		return RET_ERROR;
	}

	status = scStartStream(cam_dev_handle_);
	if (status == ScStatus::SC_OK)
	{
		CamInfoLog("[scStartStream] successful, ScStatus:%d", status);
	}
	else
	{
		CamWarnLog("[scStartStream] failed, ScStatus:%d", status);
		close_camera();
		return RET_ERROR;
	}
	
	is_cam_opened_ = true;
	return RET_OK;
#else
	return RET_OK;
#endif	
}

int32_t SDKCameraSource::close_camera(void)
{
#if __SCEPTER_SDK_CAMERA_SUPPORT__
	ScStatus status = SC_OTHERS;
	
	std::unique_lock<std::mutex> lock(cam_dev_lock_);
	if(cam_dev_handle_)
	{
		status = scCloseDevice(&cam_dev_handle_);
		if (status == ScStatus::SC_OK)
		{
			CamInfoLog("[scCloseDevice] successful, ScStatus:%d", status);
		}
		else
		{
			CamWarnLog("[scCloseDevice] failed, ScStatus:%d", status);
		}
	}
	cam_dev_handle_ = NULL;
	is_cam_opened_ = false;
#endif
	return RET_OK;
}

int32_t SDKCameraSource::update_irt(void)
{
#if __SCEPTER_SDK_CAMERA_SUPPORT__	
	ScStatus status = SC_OTHERS;
	status = scGetSensorIntrinsicParameters(cam_dev_handle_, SC_TOF_SENSOR, &camera_tof_intrin_);
	if (status == ScStatus::SC_OK)
	{
		CamInfoLog("[scGetSensorIntrinsicParameters] tof successful");
	}
	else
	{
		CamInfoLog("[scGetSensorIntrinsicParameters] tof failed, ScStatus:%d", status);
		return RET_ERROR;
	}

	CamInfoLog("Tof camera intinsic: ");
	CamInfoLog("Fx: %f", camera_tof_intrin_.fx);
	CamInfoLog("Cx: %f", camera_tof_intrin_.cx);
	CamInfoLog("Fy: %f", camera_tof_intrin_.fy);
	CamInfoLog("Cy: %f", camera_tof_intrin_.cy);

	CamInfoLog("Tof distortion coefficient: ");
	CamInfoLog("K1: %f", camera_tof_intrin_.k1);
	CamInfoLog("K2: %f", camera_tof_intrin_.k2);
	CamInfoLog("P1: %f", camera_tof_intrin_.p1);
	CamInfoLog("P2: %f", camera_tof_intrin_.p2);
	CamInfoLog("K3: %f", camera_tof_intrin_.k3);
	CamInfoLog("K4: %f", camera_tof_intrin_.k4);
	CamInfoLog("K5: %f", camera_tof_intrin_.k5);
	CamInfoLog("K6: %f", camera_tof_intrin_.k6);

	status = scGetSensorIntrinsicParameters(cam_dev_handle_, SC_COLOR_SENSOR, &camera_rgb_intrin_);
	if (status == ScStatus::SC_OK)
	{
		CamInfoLog("[scGetSensorIntrinsicParameters] rgb successful");
	}
	else
	{
		CamInfoLog("[scGetSensorIntrinsicParameters] rgb failed, ScStatus:%d", status);
		return RET_ERROR;
	}
	CamInfoLog("Rgb camera intinsic: ");
	CamInfoLog("Fx: %f", camera_rgb_intrin_.fx);
	CamInfoLog("Cx: %f", camera_rgb_intrin_.cx);
	CamInfoLog("Fy: %f", camera_rgb_intrin_.fy);
	CamInfoLog("Cy: %f", camera_rgb_intrin_.cy);

	CamInfoLog("Rgb distortion coefficient: ");
	CamInfoLog("K1: %f", camera_rgb_intrin_.k1);
	CamInfoLog("K2: %f", camera_rgb_intrin_.k2);
	CamInfoLog("P1: %f", camera_rgb_intrin_.p1);
	CamInfoLog("P2: %f", camera_rgb_intrin_.p2);
	CamInfoLog("K3: %f", camera_rgb_intrin_.k3);
	CamInfoLog("K4: %f", camera_rgb_intrin_.k4);
	CamInfoLog("K5: %f", camera_rgb_intrin_.k5);
	CamInfoLog("K6: %f", camera_rgb_intrin_.k6);

	status = scGetSensorExtrinsicParameters(cam_dev_handle_, &camera_extrin_);
	if (status == ScStatus::SC_OK)
	{
		CamInfoLog("[scGetSensorIntrinsicParameters] rgb successful");
	}
	else
	{
		CamInfoLog("[scGetSensorIntrinsicParameters] rgb failed, ScStatus:%d", status);
		return RET_ERROR;
	}
	CamInfoLog("Rgb camera extrinsic: ");
	CamInfoLog("Rotation: %f, %f, %f, %f, %f, %f, %f, %f, %f", 
				camera_extrin_.rotation[0], camera_extrin_.rotation[1],
				camera_extrin_.rotation[2], camera_extrin_.rotation[3],
				camera_extrin_.rotation[4], camera_extrin_.rotation[5],
				camera_extrin_.rotation[6], camera_extrin_.rotation[7],
				camera_extrin_.rotation[8]
			);
	CamInfoLog("Translation: %f, %f, %f", 
				camera_extrin_.translation[0], camera_extrin_.translation[1],
				camera_extrin_.translation[2]
			);
#endif
	return RET_OK;
}

void SDKCameraSource::send_trigger_signal()
{
#if __SCEPTER_SDK_CAMERA_SUPPORT__	
    uint32_t   trigger_frame_times = 0;

	{
		std::unique_lock<std::mutex> lock(trigger_frame_lock_);
		trigger_frame_times = trigger_frame_times_;
		trigger_frame_times_ = 0;
	}
	if(trigger_frame_times)
	{
		if(trigger_frame_times != 1)
		{
			CamInfoLog("====> %d signals has been received", trigger_frame_times);
		}
		switch (camera_work_mode_)
		{
		case  SC_ACTIVE_MODE:
			{
				// CamInfoLog("Trigger is always success in Active mode");
			}
			break;
		case  SC_SOFTWARE_TRIGGER_MODE:
			{
				ScStatus status = scSoftwareTriggerOnce(cam_dev_handle_);
				if (status == ScStatus::SC_OK)
				{
					// CamInfoLog("[scSoftwareTriggerOnce] successful");
				}
				else
				{
					CamInfoLog("[scSoftwareTriggerOnce] failed, ScStatus:%d", status);
				}
			}
			break;
		case  SC_HARDWARE_TRIGGER_MODE:
			CamInfoLog("Trigger failed in HardwareTrigger mode");
			break;
		default:
			break;
		}
	}

#endif
}


void SDKCameraSource::fill_out_frame()
{
	std::unique_lock<std::mutex> lock(out_frame_.out_lock_);
	node_swap(&out_frame_.p_out_frame_ , &out_frame_.p_frame_buffer_);
	out_frame_.out_flag_ = true;
	out_frame_.out_cond_.notify_all();
}

void SDKCameraSource::fill_out_frame_head(CameraFrame *p_out_frame, ScFrame *p_Frame)
{
	p_out_frame->head.steady_timestamp  = p_Frame->deviceTimestamp;
	p_out_frame->head.local_timestamp   = p_Frame->deviceTimestamp;
	p_out_frame->head.time_sync_enabled = 0;
	p_out_frame->head.frame_index       = p_Frame->frameIndex;

	CameraIntrinsicParameters *p_TofParameters = &p_out_frame->head.TofParameters;
    CameraIntrinsicParameters *p_RgbParameters = &p_out_frame->head.RgbParameters;
    CameraExtrinsicParameters *p_ExtrinsicParameters = &p_out_frame->head.ExtrinsicParameters;

	p_TofParameters->fx = camera_tof_intrin_.fx;   //!< Focal length x (pixel).
    p_TofParameters->fy = camera_tof_intrin_.fy;   //!< Focal length y (pixel).
    p_TofParameters->cx = camera_tof_intrin_.cx;   //!< Principal point x (pixel).
    p_TofParameters->cy = camera_tof_intrin_.cy;   //!< Principal point y (pixel).
    p_TofParameters->k1 = camera_tof_intrin_.k1;   //!< Radial distortion coefficient, 1st-order.
    p_TofParameters->k2 = camera_tof_intrin_.k2;   //!< Radial distortion coefficient, 2nd-order.
    p_TofParameters->p1 = camera_tof_intrin_.p1;   //!< Tangential distortion coefficient.
    p_TofParameters->p2 = camera_tof_intrin_.p2;   //!< Tangential distortion coefficient.
    p_TofParameters->k3 = camera_tof_intrin_.k3;   //!< Radial distortion coefficient, 3rd-order.
    p_TofParameters->k4 = camera_tof_intrin_.k4;   //!< Radial distortion coefficient, 4st-order.
    p_TofParameters->k5 = camera_tof_intrin_.k5;   //!< Radial distortion coefficient, 5nd-order.
    p_TofParameters->k6 = camera_tof_intrin_.k6;   //!< Radial distortion coefficient, 6rd-order.

	p_RgbParameters->fx = camera_rgb_intrin_.fx;   //!< Focal length x (pixel).
    p_RgbParameters->fy = camera_rgb_intrin_.fy;   //!< Focal length y (pixel).
    p_RgbParameters->cx = camera_rgb_intrin_.cx;   //!< Principal point x (pixel).
    p_RgbParameters->cy = camera_rgb_intrin_.cy;   //!< Principal point y (pixel).
    p_RgbParameters->k1 = camera_rgb_intrin_.k1;   //!< Radial distortion coefficient, 1st-order.
    p_RgbParameters->k2 = camera_rgb_intrin_.k2;   //!< Radial distortion coefficient, 2nd-order.
    p_RgbParameters->p1 = camera_rgb_intrin_.p1;   //!< Tangential distortion coefficient.
    p_RgbParameters->p2 = camera_rgb_intrin_.p2;   //!< Tangential distortion coefficient.
    p_RgbParameters->k3 = camera_rgb_intrin_.k3;   //!< Radial distortion coefficient, 3rd-order.
    p_RgbParameters->k4 = camera_rgb_intrin_.k4;   //!< Radial distortion coefficient, 4st-order.
    p_RgbParameters->k5 = camera_rgb_intrin_.k5;   //!< Radial distortion coefficient, 5nd-order.
    p_RgbParameters->k6 = camera_rgb_intrin_.k6;   //!< Radial distortion coefficient, 6rd-order.

	memcpy(p_ExtrinsicParameters->rotation, camera_extrin_.rotation, sizeof(camera_extrin_.rotation));
	memcpy(p_ExtrinsicParameters->translation, camera_extrin_.translation, sizeof(camera_extrin_.translation));
}

int32_t SDKCameraSource::capture_camera_data(ScFrameReady &frameReady)
{
#if __SCEPTER_SDK_CAMERA_SUPPORT__
	ScStatus status = SC_OTHERS;
	ScFrame TfdepthFrame = { 0 };
	ScFrame colorFrame = { 0 };
    CameraFrame *p_frame_buffer_ = out_frame_.p_frame_buffer_;
	
	if (frameReady.transformedDepth && frameReady.color)
	{
		p_frame_buffer_->depth_frame.reset();
		p_frame_buffer_->ir_frame.reset();
		p_frame_buffer_->rgb_frame.reset();

		status = scGetFrame(cam_dev_handle_, SC_TRANSFORM_DEPTH_IMG_TO_COLOR_SENSOR_FRAME, &TfdepthFrame);
		if (status == ScStatus::SC_OK)
		{
			// CamInfoLog("[scGetFrame] successful, ScStatus:%d, TF_DEPTH_FRAME <frameIndex>:%d", status, TfdepthFrame.frameIndex);
		}
		else
		{
			CamInfoLog("[scGetFrame] failed, ScStatus, ScStatus:%d", status);
			return RET_ERROR;
		}
		fill_out_frame_head(p_frame_buffer_, &TfdepthFrame);

		// CamInfoLog("Tof frame wxh:%dx%d frame_type:%d pixel_format:%d length:%d", TfdepthFrame.width, TfdepthFrame.height, TfdepthFrame.frameType, TfdepthFrame.pixelFormat, TfdepthFrame.dataLen);

		p_frame_buffer_->depth_frame.width  = TfdepthFrame.width;
		p_frame_buffer_->depth_frame.height = TfdepthFrame.height;
		p_frame_buffer_->depth_frame.frame_type = CameraFrameType(TfdepthFrame.frameType);
		p_frame_buffer_->depth_frame.pixel_format = CameraPixelFormat(TfdepthFrame.pixelFormat);
		p_frame_buffer_->depth_frame.p_data_buf.resize(TfdepthFrame.dataLen);
		memcpy(p_frame_buffer_->depth_frame.p_data_buf.data(), TfdepthFrame.pFrameData, TfdepthFrame.dataLen);

		status = scGetFrame(cam_dev_handle_, SC_COLOR_FRAME, &colorFrame);
		if (status == ScStatus::SC_OK)
		{
			// CamInfoLog("[scGetFrame] successful, ScStatus:%d, COLOR_FRAME <frameIndex>:%d", status, colorFrame.frameIndex);
		}
		else
		{
			CamInfoLog("[scGetFrame] failed, ScStatus, ScStatus:%d", status);
			return RET_ERROR;
		}
		// CamInfoLog("Rgb frame wxh:%dx%d frame_type:%d pixel_format:%d length:%d", colorFrame.width, colorFrame.height, colorFrame.frameType, colorFrame.pixelFormat, colorFrame.dataLen);

		p_frame_buffer_->rgb_frame.width  = colorFrame.width;
		p_frame_buffer_->rgb_frame.height = colorFrame.height;
		p_frame_buffer_->rgb_frame.frame_type = CameraFrameType(colorFrame.frameType);
		p_frame_buffer_->rgb_frame.pixel_format = CameraPixelFormat(colorFrame.pixelFormat);
		p_frame_buffer_->rgb_frame.p_data_buf.resize(colorFrame.dataLen);
		memcpy(p_frame_buffer_->rgb_frame.p_data_buf.data(), colorFrame.pFrameData, colorFrame.dataLen);
		fill_out_frame();
	}
	else
	{
		CamInfoLog("[scGetFrameReady] flag error, transformedDepth:%d color:%d", frameReady.transformedDepth, frameReady.color);
		return RET_ERROR;
	}
#endif
	return RET_OK;
}

int32_t SDKCameraSource::check_camera_status(void)
{
	std::deque<ScDeviceInfo> remove_list;
	cam_hotplug_man_.get_remove_list(remove_list);
	for(auto dev: remove_list)
	{
		if(std::string(dev.ip) == cam_ip_)
		{
			CamWarnLog("Camera IP:%s is removed", dev.ip);
			return RET_ERROR;
		}
	}
	return RET_OK;
}

int32_t SDKCameraSource::capture_data_thread(void)
{
#if __SCEPTER_SDK_CAMERA_SUPPORT__
	ScStatus status = SC_OTHERS;
	CamInfoLog("Enter the thread <capture_data_thread>");
	status = scInitialize();
	CamInfoLog("Enter the <scInitialize>");
	if (status == ScStatus::SC_OK)
	{
		CamInfoLog("[scInitialize] successful");
	}
	else
	{
		CamWarnLog("[scInitialize] failed, ScStatus: %d", status);
		return RET_ERROR;
	}
	cam_hotplug_man_.registCallback();
	status = (ScStatus)cam_hotplug_man_.registCallback();
	if (status == ScStatus::SC_OK)
	{
		CamInfoLog("[registCallback] successful");
	}
	else
	{
		CamInfoLog("[registCallback] failed, ScStatus:%d", status);
		return RET_ERROR;
	}
	while (1)
	{
		open_camera();
		if(!is_cam_opened_)
		{
			my_sleep(1);
			continue;
		}
		ScFrameReady frameReady = { 0 };
		while(1)
		{
			if(check_camera_status() == RET_ERROR)
			{
				break;
			}
			status = scGetFrameReady(cam_dev_handle_, 1200, &frameReady);
			send_trigger_signal();
			if (status == ScStatus::SC_OK)
			{
				last_frame_timestamp_ = __MY_MONO_TIMESTAMP__;
				// CamInfoLog("[scGetFrameReady] successful");
				std::unique_lock<std::mutex> lock(cam_dev_lock_);
				capture_camera_data(frameReady);
			}
			else
			{
				//CamInfoLog("[scGetFrameReady] failed, ScStatus:%d", status);
			}
		}
		close_camera();
	}

	status = scShutdown();
	if (status == ScStatus::SC_OK)
	{
		CamInfoLog("[scShutdown] successful");
	}
	else
	{
		CamWarnLog("[scShutdown] failed, ScStatus:%d", status);
		return RET_ERROR;
	}
#endif
	CamInfoLog("Exit from the capture thread");
	return RET_OK;
}

