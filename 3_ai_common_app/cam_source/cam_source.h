#pragma once
#include <stdint.h>
#include <string.h>

#include <thread>
#include <mutex>
#include <deque>
#include <string>
#include <vector>

#define DEPTH_BUF_LENGTH                                (640*480*2)
#define IR_BUF_LENGTH                                   (640*480*2)
#define CONFIDENCE_BUF_LENGTH                           (640*480*2)
#define RGB_BUF_LENGTH                                  (1920*1080*3)

#define  MAX_SUPPORT_IMAGE_W                            (1920)
#define  MAX_SUPPORT_IMAGE_H                            (1080)
#define  MAX_SUPPORT_COLOR_IMAGE_W                      (MAX_SUPPORT_IMAGE_W)
#define  MAX_SUPPORT_COLOR_IMAGE_H                      (MAX_SUPPORT_IMAGE_H)
#define  MAX_SUPPORT_TOF_IMAGE_W                        (640)
#define  MAX_SUPPORT_TOF_IMAGE_H                        (480)

#define TF_FRAME_NULL                                             (0x00 << 0)
#define TF_DEPTH_FRAME                                            (0x01 << 0)
#define TF_IR_FRAME                                               (0x01 << 1)
#define TF_RGB_FRAME                                              (0x01 << 2)
#define TF_DEPTH_TRANSFORMED_2_RGB_SPACE_FRAME                    (0x01 << 3)
#define TF_IR_TRANSFORMED_2_RGB_SPACE_FRAME                       (0x01 << 4)
#define TF_RGB_TRANSFORMED_2_DEPTH_SPACE_FRAME                    (0x01 << 5)
#define TF_FATAL_FRAME                                            (0x01 << 6)

#define TOF_INTRINSIC_PARA_SIZE                          (9)
#define TOF_DISTORTION_PARA_SIZE                         (8)
#define RGB_INTRINSIC_PARA_SIZE                          (9)
#define RGB_DISTORTION_PARA_SIZE                         (8)
#define ROTATION_PARA_SIZE                               (9)
#define TRANSLATION_PARA_SIZE                            (3)
#define TOF_CALIB_CONFIG_SIZE                            (2)
#define RGB_CALIB_CONFIG_SIZE                            (2)

enum CameraImageSourceType
{
    CAM_IMAGE_FROM_SDK = 0,
    CAM_IMAGE_FROM_UDP = 1,
};

/**
 * @brief Camera intrinsic parameters and distortion coefficients.
 */
struct CameraIntrinsicParameters
{
    double fx;   //!< Focal length x (pixel).
    double fy;   //!< Focal length y (pixel).
    double cx;   //!< Principal point x (pixel).
    double cy;   //!< Principal point y (pixel).
    double k1;   //!< Radial distortion coefficient, 1st-order.
    double k2;   //!< Radial distortion coefficient, 2nd-order.
    double p1;   //!< Tangential distortion coefficient.
    double p2;   //!< Tangential distortion coefficient.
    double k3;   //!< Radial distortion coefficient, 3rd-order.
    double k4;   //!< Radial distortion coefficient, 4st-order.
    double k5;   //!< Radial distortion coefficient, 5nd-order.
    double k6;   //!< Radial distortion coefficient, 6rd-order.
} ;

/**
 * @brief Extrinsic parameters defines the physical relationship form tof sensor to color sensor.
 */
struct CameraExtrinsicParameters
{
    double rotation[9];      //!< Orientation stored as an array of 9 double representing a 3x3 rotation matrix.
    double translation[3];   //!< Location stored as an array of 3 double representing a 3-D translation vector.
} ;


/**
 * @brief    Specifies the type of image frame.
 */
enum CameraFrameType
{
    CAMERA_FRAME_INVALID                             =-1,
    CAMERA_DEPTH_FRAME                               = 0,   //!< Depth frame with 16 bits per pixel in millimeters.
    CAMERA_IR_FRAME                                  = 1,   //!< IR frame with 8 bits per pixel.
    CAMERA_COLOR_FRAME                               = 3,   //!< Color frame with 24 bits per pixel in RGB/BGR format.
    CAMERA_TRANSFORM_COLOR_IMG_TO_DEPTH_SENSOR_FRAME = 4,   //!< Color frame with 24 bits per pixel in RGB/BGR format, that is transformed to depth
                                                        //!< sensor space where the resolution is the same as the depth frame's resolution.
                                                        //!< This frame type can be enabled using ::scSetTransformColorImgToDepthSensorEnabled().
    CAMERA_TRANSFORM_DEPTH_IMG_TO_COLOR_SENSOR_FRAME = 5,   //!< Depth frame with 16 bits per pixel, in millimeters, that is transformed to color sensor
                                                        //!< space where the resolution is same as the color frame's resolution.
                                                        //!< This frame type can be enabled using ::scSetTransformDepthImgToColorSensorEnabled().
};

/**
 * @brief    Specifies the image pixel format.
 */
enum CameraPixelFormat
{
    CAMERA_PIXEL_FORMAT_INVALID      =-1,
    CAMERA_PIXEL_FORMAT_DEPTH_MM16   = 0,   //!< Depth image pixel format, 16 bits per pixel in mm.
    CAMERA_PIXEL_FORMAT_GRAY_8       = 2,   //!< Gray image pixel format, 8 bits per pixel.

    // Color
    CAMERA_PIXEL_FORMAT_RGB_888_JPEG = 3,   //!< By jpeg decompress, color image pixel format, 24 bits per pixel RGB format.
    CAMERA_PIXEL_FORMAT_BGR_888_JPEG = 4,   //!< By jpeg decompress, color image pixel format, 24 bits per pixel BGR format.
    CAMERA_PIXEL_FORMAT_RGB_888      = 5,   //!< Without compress, color image pixel format, 24 bits per pixel RGB format.
    CAMERA_PIXEL_FORMAT_BGR_888      = 6,   //!< Without compress, color image pixel format, 24 bits per pixel BGR format.
    CAMERA_PIXEL_FORMAT_RGB_565      = 7,   //!< Without compress, color image pixel format, 16 bits per pixel RGB format.
    CAMERA_PIXEL_FORMAT_BGR_565      = 8,   //!< Without compress, color image pixel format, 16 bits per pixel BGR format.
    CAMERA_PIXEL_FORMAT_JPEG         = 9,   //!< By jpeg compress
} ;

enum CameraWorkMode
{
    CAMERA_ACTIVE_MODE           = 0x00,   //!< Enter the active mode.
    CAMERA_HARDWARE_TRIGGER_MODE = 0x01,   //!< Enter the hardware slave mode, at this time need to connect
                                       //!< the hardware trigger wire, provide hardware signal, to trigger the image.
    CAMERA_SOFTWARE_TRIGGER_MODE = 0x02,   //!< Enter the software slave mode, at this time need to invoke scSoftwareTriggerOnce, to trigger the image.
};

struct FrameHead
{
    uint32_t frame_index;
    uint8_t  time_sync_enabled;
    uint64_t steady_timestamp;
    uint64_t local_timestamp;
    CameraIntrinsicParameters TofParameters;
    CameraIntrinsicParameters RgbParameters;
    CameraExtrinsicParameters ExtrinsicParameters;
};

struct ImageFrame
{
    CameraFrameType   frame_type;
    CameraPixelFormat pixel_format;
    uint32_t width;
    uint32_t height;
    std::vector<uint8_t> p_data_buf;
    
    void reset()
    {
        frame_type   = CAMERA_FRAME_INVALID;
        pixel_format = CAMERA_PIXEL_FORMAT_INVALID;
        width = 0;
        height = 0;
    };
    bool is_valid()
    {
        if((width<=0) || (height<=0) || (frame_type == CAMERA_FRAME_INVALID) || (pixel_format == CAMERA_PIXEL_FORMAT_INVALID))
        {
            return false;
        }
        return true;
    };

    ImageFrame() = default;

    ImageFrame(const ImageFrame& other) 
    {
        frame_type   = other.frame_type;
        pixel_format = other.pixel_format;
        width        = other.width;
        height       = other.height;
        p_data_buf.resize(other.p_data_buf.size());
        memcpy(p_data_buf.data(), other.p_data_buf.data(), other.p_data_buf.size());
    }

    ImageFrame& operator=(const ImageFrame& other) 
    {
        if (this != &other) 
        {
            frame_type   = other.frame_type;
            pixel_format = other.pixel_format;
            width        = other.width;
            height       = other.height;
            p_data_buf.resize(other.p_data_buf.size());
            memcpy(p_data_buf.data(), other.p_data_buf.data(), other.p_data_buf.size());
        }
        return *this;
    }
};

struct CameraFrame
{
    FrameHead head;
    ImageFrame depth_frame;
    ImageFrame ir_frame;
    ImageFrame rgb_frame;
};

class CameraSource
{
public:
    virtual ~CameraSource() {};

    virtual int32_t init(std::string &camera_ip)  = 0;
    virtual int32_t start() = 0;
    virtual int32_t stop()  = 0;
    virtual int32_t set_work_mode(int32_t mode) = 0;
    virtual int32_t set_frame_rate(int32_t rate) = 0;
    virtual int32_t set_rgb_resolution(int32_t w, int32_t h) = 0;
    virtual int32_t get_tof_intrinsic(CameraIntrinsicParameters *p_intrinsic) = 0;
    virtual int32_t get_rgb_intrinsic(CameraIntrinsicParameters *p_intrinsic) = 0;

    virtual int32_t get_state(uint8_t *p_on) = 0;
    virtual int32_t trigger_frame() = 0;
    virtual int32_t get_frame(CameraFrame **p_frame, uint32_t timeout_ms) = 0;

};