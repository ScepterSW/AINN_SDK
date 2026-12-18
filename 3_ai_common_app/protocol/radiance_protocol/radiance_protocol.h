#pragma once

#include <memory>
#include <vector>
#include <string>
#include <future>
#include <list>
#include <map>

#include "log/device_log.h"

/*Write Command List*/
#define SLAVE_MODE_WRITE          0x02
#define EXPOSURE_TIME_WRITE       0x03
#define FRAME_RATE_WRITE          0x04
#define DEPTH_REGISTER_WRITE      0x05
#define DATA_MODE_WRITE           0x06
#define SINGLE_RANGE_WRITE        0x07
#define HDR_RANGE_WRITE           0x08
#define HDR_EXPOSURE_TIME_WRITE   0x09
#define USER_CONFIGURATION_WRITE  0x0E
#define DATA_TYPE_CONTROL_WRITE   0x0F

#define IRT_PARA_WRITE            0x10
#define MAX_DEPTH_WRITE           0x11
#define DEVICE_MODE_WRITE         0x12
#define FACTORY_PARA_WRITE        0x13
#define COMMON_PARA_WRITE         0x15
#define DEVICE_INFO_WRITE         0x18
#define ALGO_SWITCH_WRITE         0x19
#define STREAM_CTRL_WRITE         0x1b
#define FILE_TRANSFER_WRITE       0x1d
#define TEST_MODE_WRITE           0x1e
#define SLAVE_TRIGGER_WRITE       0x1f
#define RGB_CTRL_WRITE            0x22
#define MCU_CTRL_WRITE            0x23
#define PHASE_TIMING_WRITE        0x24
#define HDR_MODE_CTRL_WRITE       0x25
#define WDR_MODE_CTRL_WRITE       0x26
#define WDR_WORKING_RANGE_WRITE   0x27
#define WDR_EXPOSURE_TIME_WRITE   0x28
#define MCU_ENHANCED_CTRL_WRITE   0x29
#define FACTORY_PERIPHERAL_TEST_CTRL_WRITE 0x2C

/*Write Command List For Algorithm AI*/
#define ALGO_AI_START_WRITE             0x61
#define ALGO_AI_PARAM_WRITE             0x62
#define ALGO_AI_INPUT_IMAGE_TYPE_WRITE  0x63
#define ALGO_AI_SLAVE_MODE_WRITE        0x64
#define ALGO_AI_TIGGER_WRITE            0x65
#define ALGO_AI_UPGRADE_WRITE           0x66
#define ALGO_AI_DELETE_WRITE            0x67
#define ALGO_AI_DATA_TYPE_CONTROL_WRITE 0x68

/*Read Command List*/
#define SLAVE_MODE_READ           0x82
#define EXPOSURE_TIME_READ        0x83
#define FRAME_RATE_READ           0x84
#define DEPTH_REGISTER_READ       0x85
#define DATA_MODE_READ            0x86
#define SINGLE_RANGE_READ         0x87
#define HDR_RANGE_READ            0x88
#define HDR_EXPOSURE_TIME_READ    0x89
#define USER_CONFIGURATION_READ   0x8E
#define DATA_TYPE_CONTROL_READ    0x8F

#define IRT_PARA_READ             0x90
#define MAX_DEPTH_READ            0x91
#define DEVICE_MODE_READ          0x92
#define FACTORY_PARA_READ         0x93
#define COMMON_PARA_READ          0x95
#define DEVICE_INFO_READ          0x98
#define ALGO_PARA_READ            0x99
#define STREAM_CTRL_READ          0x9b
#define HEART_BEAT_READ           0x9c
#define FILE_TRANSFER_READ        0x9d
#define TEST_MODE_READ            0x9e
#define RGB_CTRL_READ             0xA2
#define MCU_CTRL_READ             0xA3
#define PHASE_TIMING_READ         0xA4
#define HDR_MODE_CTRL_READ        0xA5
#define WDR_MODE_CTRL_READ        0xA6
#define WDR_WORKING_RANGE_READ    0xA7
#define WDR_EXPOSURE_TIME_READ    0xA8
#define MCU_ENHANCED_CTRL_READ    0xA9
#define TOF_CAPACITY_READ         0xAA
#define RGB_CAPACITY_READ         0xAB
#define FACTORY_PERIPHERAL_TEST_CTRL_READ 0xAC

/*Read Command List For Algorithm AI*/
#define ALGO_AI_START_READ              0xE1
#define ALGO_AI_PARAM_READ              0xE2
#define ALGO_AI_INPUT_IMAGE_TYPE_READ   0xE3
#define ALGO_AI_SLAVE_MODE_READ         0xE4
#define ALGO_AI_UPGRADE_READ            0xE6
#define ALGO_AI_DATA_TYPE_CONTROL_READ  0xE8

enum ProtoFrameTypeId
{
    INVALID_TYPE_ID = 0x00,
    
    TOF_DEPTH_IR_CONFIDENCE_ID = 0xB6,
    TOF_DEPTH_ID = 0xD0,
    TOF_DEPTH_IR_ID = 0xD1,

    TOF_DEPTH_WITH_ATTR_ID = 0xD2,
    TOF_IR_WITH_ATTR_ID = 0xD3,
    TOF_CONFIDENCE_WITH_ATTR_ID = 0xD4,
    //
    RGB_WITH_ATTR_ID = 0x30,
    RGB_1080P_ID = 0x31,
    RGB_720P_ID  = 0x32,
    RGB_360P_ID  = 0x33,
    RGB_480P_ID  = 0x34,
    RGB_600P_ID  = 0x37,
    RGB_1200P_ID = 0x36,

    RAW_RGB888_ID = 0x41,
    RAW_BGR888_ID = 0x42,
    RAW_RGB565_ID = 0x43,
    RAW_BGR565_ID = 0x44,
    
    ALGO_RESULT_WITH_ATTR_ID = 0x51,
};

enum ProtoRGBFrameImageType
{
    RGB_FRAME_IMAGE_TYPE_NOT_DEFINED = 0,
    RGB_FRAME_IMAGE_TYPE_JPEG = 1,
    RGB_FRAME_IMAGE_TYPE_RGB888 = 2,
    RGB_FRAME_IMAGE_TYPE_BGR888 = 3,
    RGB_FRAME_IMAGE_TYPE_RGB565 = 4,
    RGB_FRAME_IMAGE_TYPE_BGR565 = 5,
};

enum ProtoUserConfigurationSetOption
{
    PROTO_USER_CONFIG_CLEAR = 0,
    PROTO_USER_CONFIG_SET   = 1,
};

enum ProtoUserConfigurationGetOption
{
    PROTO_USER_CONFIG_NOT_EXIST = 0,
    PROTO_USER_CONFIG_VALID     = 1,
    PROTO_USER_CONFIG_INVALID   = 2,
};


enum ProtocolOpPart
{
    PROTO_CAM_DEPTH = 0x01,
    PROTO_CAM_IR,
    PROTO_CAM_RGB,
};

enum ProtocolOpSubAlgo
{
    PROTO_ALGO_UNDISTORTION = 0x01,   //
    PROTO_ALGO_INTRINSIC_CORRECT = 0x02, //Intrinsic
    PROTO_ALGO_SPACE_FILTER = 0x03,   //
    PROTO_ALGO_TIME_FILTER = 0x04,    //
    PROTO_ALGO_PLANE_CORRECT = 0x05,  //
    PROTO_ALGO_CONFIDENCE_FILT = 0x06,
    PROTO_ALGO_OVER_EXPOSURE_FILT = 0x07,
    PROTO_ALGO_LONGRANGE_STABLE_FILT = 0x08,
    PROTO_ALGO_RANGE_CORRECT = 0x09,
    PROTO_ALGO_AUTO_EXPOSURE = 0x0A,
    PROTO_ALGO_HDR_MODE_ENABLE = 0x0B,
    PROTO_ALGO_FPN = 0x0C,
    PROTO_ALGO_FOCUS_MODE = 0x0D,
    PROTO_ALGO_IR_LSC = 0x0E,
    PROTO_ALGO_IR_GAMMA = 0x0F,
    PROTO_ALGO_MULT_RANGE_MERGE = 0x10,
    PROTO_ALGO_DEPTH2RGB_MAPPED = 0x11,
    PROTO_ALGO_RGB2DEPTH_MAPPED = 0x12,
    PROTO_ALGO_FILL_HOLE = 0x13,
    PROTO_ALGO_FLYING_PIXEL = 0x14,
};

#define FRAME_START_TAG1                              (0x02)
#define FRAME_START_TAG2                              (0x43)
#define FRAME_START_TAG3                              (0x4d)
#define FRAME_START_TAG4                              (0x44)

#define BASE_PROTOCOL_MAX_VALID_FRAME_SIZE            (UINT16_MAX - 1024)
#define BASE_PROTOCOL_BUFFER_SIZE                     (UINT16_MAX - 512)
#define PROTOCOL_SEND_BUFFER_SIZE                     (2*1024*1024)

enum ProtocolParseFuncReturn
{
    PROTO_PARSE_RET_BASE = 0,
    PROTO_PARSE_OK,
    PROTO_PARSE_ERROR,
};

enum ProtocolProcessFuncReturn
{
    PROTO_PROCESS_RET_BASE = 0,
    PROTO_PROCESS_OK,
    PROTO_PROCESS_FAIL,
};

enum ProtocolEncodeFuncReturn
{
    PROTO_ENCODE_BASE = 0,
    PROTO_ENCODE_OK,
    PROTO_ENCODE_ERROR,
};

enum ProtocolProcessCommandErrorCode
{
    PROTO_CMD_PROC_OK = 0,
    PROTO_CMD_PROC_FAILED,
    PROTO_CMD_NOT_SUPPORTED, /*Command ID is not supported*/
    PROTO_CMD_CONTENT_NOT_SUPPORTED, /*Command content is not supported*/
    PROTO_CMD_VALID_DATA_LENGTH_ERROR, /*Length of 'valid data' is error*/
    PROTO_CMD_DEPTH_SENSOR_NOT_PRESENT,  // 5
    PROTO_CMD_RGB_SENSOR_NOT_PRESENT,
    PROTO_CMD_LASER_OVER_TEMPERATURE,   //
    PROTO_CMD_OPTION_NOT_MATCH_CURRENT_STATE, //8
    PROTO_CMD_LAST_PROCESS_HAS_NOT_COMPLETED, //9 The last command processing has not completed
    
    PROTO_CMD_MORPHAI_LIBRARY_NOT_PRESENT = 99,
    PROTO_CMD_MORPHAI_ERROR_CODE_BASE     = 100,
};

class ProtocolFrame
{
public:
    ProtocolFrame()
    {
        memset(start_tag, 0x00, sizeof(start_tag));
        command_id = 0x00;
        frame_number = 0x00;
        data.clear();
        checksum = 0x00;
        error_code = 0x00;
    }

public:
    uint8_t  start_tag[4];
    uint16_t command_id;
    uint8_t  frame_number;
    std::vector<uint8_t> data;
    uint8_t  error_code;
    uint8_t  checksum;
};

struct ProtocolAsyncTask
{
    uint8_t task_running = false;
    std::vector<uint8_t> data;
    std::vector<uint8_t> task_data;
    std::future<int32_t> async_task;
};

using CommandHandlerFunc = std::function<int32_t(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame)>;

class RadianceProtocol
{
public:
    RadianceProtocol();
    virtual ~RadianceProtocol();
    virtual void reset();
    virtual int32_t process_frame(uint8_t *p_in_data, int32_t in_data_len, uint8_t *p_out_data, int32_t *p_out_data_len, int32_t out_data_buffer_size);
    virtual int32_t process_request(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame);

    virtual void register_cmd_handler(uint16_t cmd_id, CommandHandlerFunc p_cmd_handle_func);
    virtual void unregister_cmd_handler(uint16_t cmd_id);

    virtual int32_t parse_cmd_request();
    virtual uint8_t check_cmd_id(uint16_t command_id );
    virtual uint8_t check_cmd_frame_length(uint32_t frame_length );
    virtual uint8_t checksum(uint8_t *p_data, int32_t len );
    virtual int32_t encode_cmd_reponse(ProtocolFrame *p_out_frame, uint8_t *p_out_data, int32_t *p_out_data_len, uint32_t out_data_buffer_size);
    virtual void construct_cmd_response_without_data(ProtocolFrame *p_in_frame, uint8_t error_code, ProtocolFrame *p_out_frame);
    virtual void construct_cmd_response_with_data(ProtocolFrame *p_in_frame, uint8_t error_code, std::vector<uint8_t> &data, ProtocolFrame *p_out_frame);

    virtual uint8_t get_rgb_image_type_id(void *p_rgb_frame);
    virtual uint8_t get_tof_image_type_id(bool depth_enabled, bool ir_enabled, bool confid_enabled);
    virtual int32_t encode_data_frame(void *p_comb_frame, uint8_t *p_out_buffer, uint32_t *p_out_len, uint32_t buffer_size);

    virtual int32_t is_command_id_in_async_whitelist(uint16_t command_id);
public:
    ProtocolAsyncTask async_task_slot_;

private:
    void dump_protocol_frame(ProtocolFrame *p_frame, std::string &&tag);
    int32_t is_async_task_completed(uint16_t command_id, ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame);
    
    int32_t frame_data_len_ = 0;
    uint8_t frame_data_buf_[BASE_PROTOCOL_BUFFER_SIZE];
    std::list<ProtocolFrame> proto_frame_vec_;
    std::map<uint16_t, CommandHandlerFunc> command_handler_pool_;
};

