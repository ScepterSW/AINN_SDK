#pragma once
#include <memory>
#include <vector>
#include <string>
#include <future>
#include <list>
#include <map>

#include "radiance_protocol.h"

enum ParaSyncTypeId
{
    PARA_TYPEID_1F = 0x1f,
    PARA_TYPEID_2C = 0x2c,
    PARA_TYPEID_2E = 0x2e,
    PARA_TYPEID_2F = 0x2f,
    PARA_TYPEID_30 = 0x30,
    PARA_TYPEID_52 = 0x52
};

enum CommonParamterOption
{
    TOF_RESOLUTION_OPTION    = 0x01,
    RGB_RESOLUTION_OPTION    = 0x02,
    TOF_GAMMA_GAIN_OPTION    = 0x04,
    TOF_BG_THRESHOLD_OPTION  = 0x05,
    LD_CONFIG_OPTION         = 0x06,
    ANTI_CONFIG_OPTION       = 0x07,
    SLAVE_N_VALUE_OPTION     = 0x08,
    EXP_WIN_ROI_OPTION       = 0x09,
};

enum TofCapacityOption
{
    TOF_RESOLUTION_CAPACITY = 0x01,
};

enum RgbCapacityOption
{
    RGB_RESOLUTION_CAPACITY = 0x01,
};

enum IRTParameterOption
{
    IRT_TOF_INTRINSIC_OPTION    = 0x00,
    IRT_TOF_DISTORTION_OPTION   = 0x01,
    IRT_COLOR_INTRINSIC_OPTION  = 0x02,
    IRT_COLOR_DISTORTION_OPTION = 0x03,
    IRT_ROTATION_OPTION         = 0x04,
    IRT_TRANSLATION_OPTION      = 0x05,
};

enum DeviceFactoryParamOption
{
    DEVICE_FACTORY_SN_OPTION = 0x02,
    DEVICE_FACTORY_SW_VERSION_OPTION = 0x03,
    DEVICE_FACTORY_FLASH_OPTION = 0x05,
    DEVICE_FACTORY_RANGE_LIST_OPTION = 0x06,
    DEVICE_FACTORY_DATAMODE_LIST_OPTION = 0x07,
    DEVICE_FACTORY_APC_OPTION = 0x08,
    DEVICE_FACTORY_LD_DRIVER_OPTION = 0x09,
    DEVICE_FACTORY_LD_OPTION = 0x0A,
    DEVICE_FACTORY_TEMPERATURE_COMPENSATION_OPTION = 0x0B,
};

#pragma pack(1)

struct FrameTimestampStructure
{
    uint8_t  type; // 0x1F
    uint32_t size;// The length of the following valid data 
    uint64_t timestamp_ms;
};

#define LOWER_POWER_NBIT        8 //bit index in mode flag

struct AlgoCmdCtrl
{
    uint8_t option; // 0:only update variable 1:update including variable and configfile
    uint8_t switch_type; // 
    uint8_t part; // 
    union AlgoSwitch
    {
        struct AlgoSwitchState
        {
            uint8_t on_off;// 1:on 0:off
        } swith_state;
        struct SubAlgoPara
        {
            uint8_t sub_algo_type; // 
            uint8_t on_off;
            uint8_t p_value[16];
        } sub_algo_para;
    } algo_switch;
};

struct AlgoCmdReq
{
    uint8_t option; // 0:only update variable 1:update including variable and configfile
    uint8_t switch_type; // 
    uint8_t part; // 
    uint8_t sub_algo; // 
};
#pragma pack()

class AiCommonDevice;
class DeviceConfig;
class AlgorithmWrapper;
class DeviceBridge;

class RadianceProtocolHandler : public RadianceProtocol
{
public:
    RadianceProtocolHandler(std::shared_ptr<DeviceBridge> p_device_bridge);
    ~RadianceProtocolHandler();

    virtual int32_t is_command_id_in_async_whitelist(uint16_t command_id);
    virtual int32_t encode_data_frame(void *p_comb_frame, uint8_t *p_out_buffer, uint32_t *p_out_len, uint32_t buffer_size);
private:
    #pragma pack(1)
    struct ResultFrameAttribution
    {
        union ExtendAttr
        {
            struct StructItem
            {
                uint64_t timestamp;
            }struct_item;
            uint8_t reserved[8];
        } ext_attr;
    };
    #pragma pack()

    /*Command pipe functions*/
    void init_cmd_handler_map(void);

    /*Algorithm AI Interfaces*/
    int32_t handle_algo_AI_start_stop_read_by_async_task(uint8_t *p_start_AI_flag);
    int32_t handle_algo_AI_start_stop_write(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame);
    int32_t handle_algo_AI_start_stop_read(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame);

    int32_t handle_algo_AI_param_write(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame);
    int32_t handle_algo_AI_param_read(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame);

    int32_t handle_algo_AI_input_image_type_write(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame);
    int32_t handle_algo_AI_input_image_type_read(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame);

    int32_t handle_algo_AI_work_mode_write(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame);
    int32_t handle_algo_AI_work_mode_read(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame);
    int32_t handle_algo_AI_trigger_write(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame);

    int32_t handle_algo_AI_data_control_write(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame);
    int32_t handle_algo_AI_data_control_read(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame);

    int32_t encode_alg_timestamp_frame(uint8_t *p_send_buffer, uint32_t *p_data_send_size, void *p_comb_frame);
    int32_t encode_alg_result_frame(uint8_t *p_send_buffer, uint32_t *p_data_send_size, void *p_comb_frame);

    int32_t wait_async_task_finished(uint32_t max_wait_ms=1300);

private:
    std::shared_ptr<DeviceBridge>    p_device_bridge_ = NULL;

    std::vector<uint16_t> common_whitelist_cmd_id_vec_;
    std::vector<uint16_t> spec_whitelist_cmd_id_vec_; 
};

