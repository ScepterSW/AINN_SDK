#pragma once
#include <functional>
#include <stdint.h>
#include <vector>

#ifdef ALG_EXPORT_ON
#ifdef _WIN32
#define ALG_API_EXPORT __declspec(dllexport)
#else
#define ALG_API_EXPORT __attribute__((visibility("default")))
#endif
#else
#ifdef _WIN32
#define ALG_API_EXPORT __declspec(dllimport)
#else
#define ALG_API_EXPORT __attribute__((visibility("default")))
#endif
#endif

#ifdef __cplusplus
#define ALG_C_API_EXPORT extern "C" ALG_API_EXPORT
#else
#define ALG_C_API_EXPORT ALG_API_EXPORT
#endif

//Specifies the type of image frame.
typedef enum FrameTypeEnum
{
    FRAME_DEPTH = 0,                                    //Depth frame with 16 bits per pixel in millimeters.
    FRAME_IR = 1,                                       //IR frame with 8 bits per pixel.
    FRAME_RGB = 2,                                      //Color frame with 24 bits per pixel in RGB format.
    FRAME_TRANSFORM_DEPTH_IMG_TO_COLOR_SENSOR = 3,      //Depth frame with 16 bits per pixel, in millimeters, that is transformed to color sensor
                                                        //space where the resolution is same as the color frame's resolution.
    FRAME_TRANSFORM_COLOR_IMG_TO_DEPTH_SENSOR = 4,      //Color frame with 24 bits per pixel in RGB format, that is transformed to depth
                                                        //sensor space where the resolution is the same as the depth frame's resolution.

}FRAME_TYPE_E;

//Specifies the image pixel format.
typedef enum AlgoPixelFormatEnum
{
	ALGO_PIXEL_FORMAT_DEPTH_MM16 = 0,      //Depth image pixel format, 16 bits per pixel in mm.
    ALGO_PIXEL_FORMAT_GRAY_8 = 2,          //Gray image pixel format, 8 bits per pixel
    ALGO_PIXEL_FORMAT_RGB_888 = 5,         //Without compress, color image pixel format, 24 bits per pixel RGB format.    
}ALGO_PIXEL_FORMAT_E;

typedef enum AlgorithmReturnEnum
{
    ALGO_RET_OK = 0,
    ALGO_RET_FAIL = 1,
    ALGO_RET_CONFIG_FILE_NOT_FOUND = 2,
    ALGO_RET_CONFIG_FILE_LOAD_NG = 3,
    ALGO_RET_DETECTED_PLANE_NG = 4,
    ALGO_RET_BG_CALIBRATION_PARAMS_NOT_FOUND = 5,
    ALGO_RET_BG_CALIBRATION_PARAMS_LOAD_NG = 6,
    ALGO_RET_TOO_MUCH_DIFFERENCE_IN_FRAMES = 7,
    ALGO_RET_GET_FRAME_TIMEOUT = 8,
    ALGO_RET_ETHERNET_CALLBACK_NG = 9,
    ALGO_RET_RS485_CALLBACK_NG = 10,
    ALGO_RET_GPIO_CALLBACK_NG = 11,
    ALGO_RET_LED_CALLBACK_NG = 12,
    ALGO_RET_INPUT_PARAMS_INVALID = 13,
    ALGO_RET_NOT_INIT = 14,
    ALGO_RET_NOT_SUPPORT = 15,
    ALGO_RET_NOT_START = 16,
    ALGO_RET_SAVE_PARAMS_NG = 17,
    ALGO_RET_NO_TRIGGER = 18,
    // TODO: more err_code ...
} ALGO_RET_E;

typedef enum AlgorithmStateEnum
{
    ALGO_STATE_RUNNING = 0,            //
    ALGO_STATE_ERROR = 1,              //
    ALGO_STATE_IDLE = 2,               //
    ALGO_STATE_BG_CALIBRATING = 3,     //
    //TODO: more state ...
}ALGO_STATE_E;

//Specifies the ID of the parameter
typedef enum ParamID
{
    PARAM_VERSION = 0x00,                      // The version of the Algorithm library
    PARAM_NAME = 0x01,                         // The name of the Algorithm library

    PARAM_ERROR_MSG = 0x10,                    // The detailed error message for the latest failed command
    PARAM_STATUS = 0x11,                       // The status of the Algorithm library
    PARAM_DATA_TYPE = 0x12,                    //
    PARAM_MODE_TYPE = 0x13,                    //
    PARAM_GROUND_HALF_SIZE = 0x14,             //
    PARAM_GROUND_PLANE_PARAMS = 0x15,          //
    PARAM_SEPARATE_THRESHOLD = 0x16,           //
    PARAM_CONNECTED_THRESHOLD = 0x17,          //
    PARAM_MOUNTING_ANGLE_THRESHOLD = 0x18,     //
    PARAM_RGB_INTRINSIC = 0x19,                //
    PARAM_IRREGULAR_HEIGHT_MEAN_COUNT = 0x22,  //
    PARAM_MEASUREMENT_DATUM_POINT = 0x23,      //The Measuring datum point
    PARAM_CAMERA_HEIGHT = 0x24,                //The camera height
    PARAM_ROI3D = 0x25,                        //The 3D roi length, width, height
    PARAM_OBJECT_SIZE = 0x26,                  //The size of single object(L, W)
    PARAM_SORT_TYPE = 0x27,                    //The sort type of results
    PARAM_SORT_CONTEXT = 0x28,                 //The params of sort
    PARAM_FILTER_THRESHOLD = 0x29,             //The object plane filter threshold
    PARAM_ROI3D_TOP_PIXEL = 0x2A,              //The pixel coordinates of the center and vertex of the top surface of the 3D ROI
    PARAM_LAYER_THRESHOLD = 0x2D,              //The layer threshold for deleting bottom object.

    PARAM_BG_CALIBRATION_START = 0x30,         // Start background calibration
    PARAM_BG_CALIBRATION_STATE = 0x31,         // The state of background calibration
    PARAM_BG_THRESHOLD = 0x32,                 // The Threshold when the input image is separated from the background
    PARAM_BG_ENABLE = 0x33,                    // Sets the background image to enable or disable
    PARAM_BG_DELETE = 0x34,                    // Delete the background calibration parameter
    PARAM_TRIGGER = 0x35,                      // Trigger VolMeasure
    PARAM_SAVEDATA = 0x36,                     // Save offline data

    PARAM_HANDEYE_CALIBRATION_ENABLE = 0x40,   // Hand-eye calibration enabled

    PARAM_OFFLINE_ADD = 0xFE,
    PARAM_OFFLINE_REDUCE = 0xFF
} PARAM_ID_E;

//value can be combined.eg:DEBUG_STATE|DEBUG_OBJECTINFO
typedef enum DataType
{
    DATA_NONE = 0x0,
    DATA_OBJECTINFO = 0x1,
    DATA_DEPTH = 0x4, // U16@320*240
    DATA_COLOR = 0x8,
    RESULT_Mark = 0x10,
    DATA_ALL = DATA_OBJECTINFO | DATA_DEPTH | DATA_COLOR,
}DATA_TYPE_E;

enum ModelType
{
    Model_UNKNOWN = -1,
    Model_Box = 0,
    Model_Sack = 1,
    Model_Max,
};

typedef enum OutputType
{
    OUTPUT_NONE = 0,
    OUTPUT_INTERNET = 0x01,
    OUTPUT_GPIO = 0x02,
    OUTPUT_RS485 = 0x04,
    OUTPUT_LED = 0x08,
}OUPUT_TYPE_E;

typedef enum OutputHandleType
{
    OUTPUT_HANDLE_LED = 0,
    OUTPUT_HANDLE_GPIO = 1,
    OUTPUT_HANDLE_UART = 2,
} OUTPUT_HANDLE_TYPE_E;

#pragma pack(push, 1)

struct DetectedRange
{
    uint16_t min;
    uint16_t max;
};

struct Point2U16
{
    uint16_t x;
    uint16_t y;
};

typedef struct Vect3s
{
    int16_t x;
    int16_t y;
    int16_t z;
}VECT3S_T;

typedef struct
{
    std::vector<Point2U16> points;    // the 2D points of the object corners
} Result2D;

typedef struct
{
    VECT3S_T centerInWorld;    // the center point in the world coordinate system
    float xAngle;              // the rotation angle of the object about the x-axis,, in degrees [0,90]
    uint32_t length;    // the length of the object: unit is mm
    uint32_t width;     // the width of the object: unit is mm
    uint32_t height;    // the height of the object: unit is mm
} Result3D;

typedef struct
{
    uint32_t id;        // the object id,start from 1
    uint16_t type;     // the object type: 0 - box; 1 - sack
    Result2D result2D;  // the 2D information of the object
    Result3D result3D;  // the 3D information of the object    
} VolResult;

//image frame data
typedef struct CameraSingleFrame
{
    uint32_t frame_no;
    uint64_t timestamp;
    FRAME_TYPE_E frame_type;
    ALGO_PIXEL_FORMAT_E pixel_format;
    uint32_t width;
    uint32_t height;
    uint32_t data_len;
    uint8_t *p_data;
}CAM_SINGLE_FRAME_T;

//intrinsic parameters and external parameters for tof lens and color lens 
typedef struct LensParameters
{
    float tofIntrinsic[4];     //intrinsic parameters for tof lens: cx,cy,fx,fy
    float colorIntrinsic[4];   //intrinsic parameters for color lens:cx,cy,fx,fy
	float rotation[9];         //Orientation stored as an array of 9 float representing a 3x3 rotation matrix. The rotation matrix from ToF lens to color lens.
    float translation[3];      //Location stored as an array of 3 float representing a 3-D translation vector. The translation matrix from ToF lens to color lens.
}LENS_PARAMETERS_T;

//image frame data and lens's parameters
//When multiple frames of synchronized images are transmitted, the images are stored in image type (@FrameTypeEnum) order.
//For example, when both the color image and the transformed depth image are transferred,
//p_frame[0] holds the color image and p_frame[1] holds the transformed depth image. 
typedef struct CameraJointFrame
{
    uint8_t frame_cnt;                  //the count of frames
    CAM_SINGLE_FRAME_T *p_frame;        //frame data array
    LENS_PARAMETERS_T lens_parameters;  //the Parameters of Lens
}CAM_JOINT_FRAME_T;

typedef struct AlgorithmModuleState
{
    uint8_t state;//refer to AlgorithmStateEnum
    uint8_t errorCode;
}ALGO_MODULE_STATE_T;

//Initialization parameters of the algorithm
typedef struct AlgorithmInitParam
{
    /*The root directory of the algorithm module. The default root is /userdata/algorithm_data.
    A typical directory structure is as follows:
    
    ./
    |-- lib
    |   `-- libalg.so
    `-- config
        `-- safety.json
        `-- background.bin
    */
    const char *p_alg_root_dir;

    using ALGO_PROCESS_CB_FUNC_T = std::function<void (uint64_t timestamp, const char *p_proc_result, uint32_t result_len)>; 
	ALGO_PROCESS_CB_FUNC_T process_cb_func;
}ALGO_INIT_PARAM_T;

#pragma pack (pop)