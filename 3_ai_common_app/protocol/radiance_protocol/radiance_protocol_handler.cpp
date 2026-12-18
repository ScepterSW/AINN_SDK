#include <cstring>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <thread>
#include <string.h>

#include <future>
#include <cinttypes>
#include <cassert>

#include "radiance_protocol.h"
#include "radiance_protocol_handler.h"

#include "log/device_log.h"
#include "misc/misc_func.h"
#include "version/version.h"


#include "device_bridge.h"
#include "algo_wrapper.h"

RadianceProtocolHandler::RadianceProtocolHandler(std::shared_ptr<DeviceBridge> p_device_bridge):
    p_device_bridge_(p_device_bridge)
{
    init_cmd_handler_map();
}

RadianceProtocolHandler::~RadianceProtocolHandler()
{
    //
}

void RadianceProtocolHandler::init_cmd_handler_map(void)
{
    using std::placeholders::_1;
    using std::placeholders::_2;
    /*Register command write handler*/

    //Morph AI Interface
    register_cmd_handler(ALGO_AI_START_WRITE, std::bind(&RadianceProtocolHandler::handle_algo_AI_start_stop_write, this, _1, _2));
    register_cmd_handler(ALGO_AI_PARAM_WRITE, std::bind(&RadianceProtocolHandler::handle_algo_AI_param_write, this, _1, _2));
    register_cmd_handler(ALGO_AI_INPUT_IMAGE_TYPE_WRITE, std::bind(&RadianceProtocolHandler::handle_algo_AI_input_image_type_write, this, _1, _2));
    register_cmd_handler(ALGO_AI_SLAVE_MODE_WRITE, std::bind(&RadianceProtocolHandler::handle_algo_AI_work_mode_write, this, _1, _2));
    register_cmd_handler(ALGO_AI_TIGGER_WRITE, std::bind(&RadianceProtocolHandler::handle_algo_AI_trigger_write, this, _1, _2));
    register_cmd_handler(ALGO_AI_DATA_TYPE_CONTROL_WRITE, std::bind(&RadianceProtocolHandler::handle_algo_AI_data_control_write, this, _1, _2));

    register_cmd_handler(ALGO_AI_START_READ, std::bind(&RadianceProtocolHandler::handle_algo_AI_start_stop_read, this, _1, _2));
    register_cmd_handler(ALGO_AI_PARAM_READ, std::bind(&RadianceProtocolHandler::handle_algo_AI_param_read, this, _1, _2));
    register_cmd_handler(ALGO_AI_INPUT_IMAGE_TYPE_READ, std::bind(&RadianceProtocolHandler::handle_algo_AI_input_image_type_read, this, _1, _2));
    register_cmd_handler(ALGO_AI_SLAVE_MODE_READ, std::bind(&RadianceProtocolHandler::handle_algo_AI_work_mode_read, this, _1, _2));
    register_cmd_handler(ALGO_AI_DATA_TYPE_CONTROL_READ, std::bind(&RadianceProtocolHandler::handle_algo_AI_data_control_read, this, _1, _2));

}

int32_t RadianceProtocolHandler::encode_alg_result_frame(uint8_t *p_send_buffer, uint32_t *p_data_send_size, void *p_comb_frame)
{
    AlgoCombinedFrame *p_alg_cmb_frame =  (AlgoCombinedFrame *)p_comb_frame;
    
    if(p_alg_cmb_frame->p_result->content_len > 0)
    {
        uint32_t encode_frame_index = 0;
        uint8_t *p_frame_buffer = p_send_buffer + (*p_data_send_size);
        //Type ID
        p_frame_buffer[encode_frame_index] = ALGO_RESULT_WITH_ATTR_ID;
        encode_frame_index ++;

        //Result length
        uint32_t frame_length = p_alg_cmb_frame->p_result->content_len + sizeof(ResultFrameAttribution);
        memcpy((p_frame_buffer + encode_frame_index), &frame_length, sizeof(frame_length));
        encode_frame_index += sizeof(uint32_t);

        ResultFrameAttribution *p_result_attr = (ResultFrameAttribution *)&p_frame_buffer[encode_frame_index];

        memset( p_result_attr->ext_attr.reserved, 0x00,  sizeof( p_result_attr->ext_attr.reserved));
        if(p_alg_cmb_frame->p_result->time_sync_enbaled)
        {
            p_result_attr->ext_attr.struct_item.timestamp = p_alg_cmb_frame->p_result->local_timestamp;
        }
        else
        {
            p_result_attr->ext_attr.struct_item.timestamp = p_alg_cmb_frame->p_result->steady_timestamp;
        }
        encode_frame_index += sizeof(ResultFrameAttribution);

        //data
        memcpy(p_frame_buffer + encode_frame_index, p_alg_cmb_frame->p_result->content, p_alg_cmb_frame->p_result->content_len);
        encode_frame_index += p_alg_cmb_frame->p_result->content_len;

        (*p_data_send_size) +=  encode_frame_index;

        // DeviceHexDump((uint8_t *)p_alg_cmb_frame->p_result->content, std::min(p_alg_cmb_frame->p_result->content_len, (uint32_t)256), "Raw Result\n");
        // ProtoInfoLog("Send result timestamp:%" PRIu64 ", length:%u\n", p_result_attr->ext_attr.struct_item.timestamp, p_alg_cmb_frame->p_result->content_len);
    }
    return RET_OK;
}

int32_t RadianceProtocolHandler::encode_data_frame(void *p_comb_frame, uint8_t *p_out_buffer, uint32_t *p_out_len, uint32_t buffer_size)
{
#if 1
    AlgoCombinedFrame *p_alg_cmb_frame =  (AlgoCombinedFrame *)p_comb_frame;
    
    uint32_t image_data_size = 0;

    uint8_t *p_data_header            = p_out_buffer + 0;
    uint8_t *p_image_buffer           = p_out_buffer + 9;
    uint32_t image_buffer_max_thres   = buffer_size  - 9;

    {
        encode_alg_result_frame(p_image_buffer, &image_data_size, p_alg_cmb_frame);
        if(image_data_size >= image_buffer_max_thres)
        {
            ProtoInfoLog("For result, data_send size %d >= max:%u \n", image_data_size, image_buffer_max_thres);
            assert(image_data_size < image_buffer_max_thres);
        }
    }
    
    uint8_t byte_index = 0;
    p_data_header[byte_index++] = FRAME_START_TAG1;
    p_data_header[byte_index++] = FRAME_START_TAG2;
    p_data_header[byte_index++] = FRAME_START_TAG3;
    p_data_header[byte_index++] = FRAME_START_TAG4;
    uint32_t valid_data_length = image_data_size;

    if (valid_data_length > PROTOCOL_SEND_BUFFER_SIZE-1024)
    {
        ProtoWarnLog("Because buffer size is too large,encode data unsuccessed\n");
        return PROTO_PROCESS_FAIL;
    }    

    memcpy(&p_data_header[byte_index], &valid_data_length, sizeof(valid_data_length));
    byte_index += sizeof(uint32_t);
    p_data_header[byte_index] = checksum(p_data_header, byte_index);
    byte_index ++;
    *p_out_len = byte_index + image_data_size;
    // ProtoDebugLog("encode data frame length:%d ok\n", (*p_out_len));
    // DeviceHexDump(p_out_buffer, std::min(32, (int32_t)(*p_out_len)), "send:\n");
#endif
    return PROTO_PROCESS_OK;
}

int32_t RadianceProtocolHandler::handle_algo_AI_start_stop_read_by_async_task(uint8_t *p_start_AI_flag)
{
    std::shared_ptr<AlgorithmWrapper> p_algo_handle_ = p_device_bridge_->p_algo_handle_;
    auto &async_task = async_task_slot_;
    uint8_t start_state = false;
    p_algo_handle_->get_start_stop_state( &start_state );
    wait_async_task_finished();
    if(async_task.task_running)
    {
        start_state = !start_state;
        ProtoWarnLog("Change the state value to %d, because the async task has not been finished\n", start_state);
    }
    *p_start_AI_flag = start_state;
    return RET_OK;
}

int32_t RadianceProtocolHandler::handle_algo_AI_start_stop_write(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame)
{
    std::shared_ptr<AlgorithmWrapper> p_algo_handle_ = p_device_bridge_->p_algo_handle_;
    if((p_algo_handle_== NULL) || WRAPPER_RET_OK != p_algo_handle_->initialized_ok())
    {
        ProtoWarnLog("Algorithm AI initialization has failed\n");
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_MORPHAI_LIBRARY_NOT_PRESENT, p_out_frame);
        return PROTO_PROCESS_FAIL; 
    }
    if(p_in_frame->data.size() <= 0)
    {
        ProtoWarnLog("Command length:%lu is error\n", p_in_frame->data.size());
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_VALID_DATA_LENGTH_ERROR, p_out_frame);
        return PROTO_PROCESS_FAIL;
    }

    uint8_t start_AI_flag = p_in_frame->data[0];
    ProtoInfoLog("Algorithm AI control to --> %s\n", start_AI_flag?"Start":"Stop");

    uint8_t current_start_state = false;
    p_algo_handle_->get_start_stop_state(&current_start_state);
    if(current_start_state == start_AI_flag)
    {
        ProtoWarnLog("The input algorithm state is same as old, return\n");
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_PROC_OK, p_out_frame);
        return PROTO_PROCESS_OK;
    }

    if (start_AI_flag)
    {   
        // uint8_t op_code = p_algo_handle_->start();
        uint8_t op_code = p_device_bridge_->start_ai();
        if(op_code != WRAPPER_RET_OK)
        {
            ProtoWarnLog("Start algo AI failed\n");
            construct_cmd_response_without_data(p_in_frame, (PROTO_CMD_MORPHAI_ERROR_CODE_BASE + op_code), p_out_frame);
            return PROTO_PROCESS_FAIL;
        }
    }
    else
    {
        // uint8_t op_code = p_algo_handle_->stop();
        uint8_t op_code = p_device_bridge_->stop_ai();
        if(op_code != WRAPPER_RET_OK)
        {
            ProtoWarnLog("Stop algo AI failed\n");
            construct_cmd_response_without_data(p_in_frame, (PROTO_CMD_MORPHAI_ERROR_CODE_BASE + op_code), p_out_frame);
            return PROTO_PROCESS_FAIL;
        }
    }
    spec_whitelist_cmd_id_vec_.clear();
    spec_whitelist_cmd_id_vec_.push_back(ALGO_AI_START_READ);
    construct_cmd_response_without_data(p_in_frame, PROTO_CMD_PROC_OK, p_out_frame);
    return PROTO_PROCESS_OK;
}

int32_t RadianceProtocolHandler::handle_algo_AI_start_stop_read(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame)
{
    std::shared_ptr<AlgorithmWrapper> p_algo_handle_ = p_device_bridge_->p_algo_handle_;
    if ((p_algo_handle_== NULL) || WRAPPER_RET_OK != p_algo_handle_->initialized_ok())
    {
        ProtoWarnLog("Algorithm AI initialization has failed\n");
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_MORPHAI_LIBRARY_NOT_PRESENT, p_out_frame);
        return PROTO_PROCESS_FAIL; 
    }
    std::vector<std::uint8_t> out_data;
    
    uint8_t state = false;

    handle_algo_AI_start_stop_read_by_async_task(&state);

    out_data.assign(1, 0);
    out_data[0] = state;
    construct_cmd_response_with_data(p_in_frame, PROTO_CMD_PROC_OK, out_data, p_out_frame);
    return PROTO_PROCESS_OK;
}

int32_t RadianceProtocolHandler::handle_algo_AI_param_write(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame)
{
    std::shared_ptr<AlgorithmWrapper> p_algo_handle_ = p_device_bridge_->p_algo_handle_;
    if ((p_algo_handle_== NULL) || WRAPPER_RET_OK != p_algo_handle_->initialized_ok())
    {
        ProtoWarnLog("Algorithm AI initialization has failed\n");
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_MORPHAI_LIBRARY_NOT_PRESENT, p_out_frame);
        return PROTO_PROCESS_FAIL; 
    }
    std::vector<uint8_t> in_data = p_in_frame->data;
    DeviceHexDump(in_data.data(), std::min((uint32_t)128, (uint32_t)in_data.size()), "===> Set ALG:\n");
    std::vector<uint8_t> out_data;
    out_data.resize(0);
    uint8_t op_code = p_algo_handle_->set_param(in_data, out_data);
    if( ALGO_RET_OK != op_code)
    {
        ProtoWarnLog("Set algo param length:%u failed\n", (uint32_t)in_data.size());
        construct_cmd_response_without_data(p_in_frame, (PROTO_CMD_MORPHAI_ERROR_CODE_BASE + op_code), p_out_frame);
        return PROTO_PROCESS_FAIL;
    }
    ProtoWarnLog("Set algo param OK\n");
    DeviceHexDump(out_data.data(), std::min((uint32_t)128, (uint32_t)out_data.size()) , "<=== Set ALG Result:\n");
    construct_cmd_response_with_data(p_in_frame, PROTO_CMD_PROC_OK, out_data, p_out_frame);
    return PROTO_PROCESS_OK;
}

int32_t RadianceProtocolHandler::handle_algo_AI_param_read(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame)
{
    std::shared_ptr<AlgorithmWrapper> p_algo_handle_ = p_device_bridge_->p_algo_handle_;
    if ((p_algo_handle_== NULL) || WRAPPER_RET_OK != p_algo_handle_->initialized_ok())
    {
        ProtoWarnLog("Algorithm AI initialization has failed\n");
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_MORPHAI_LIBRARY_NOT_PRESENT, p_out_frame);
        return PROTO_PROCESS_FAIL; 
    }
    std::vector<uint8_t> in_data = p_in_frame->data;
    if(in_data.size() > 0)
    {
        DeviceHexDump(in_data.data(), std::min((uint32_t)128, (uint32_t)in_data.size()), "===> Get ALG:\n");
    }
    std::vector<uint8_t> out_data;
    out_data.resize(0);
    
    uint8_t op_code = p_algo_handle_->get_param(in_data, out_data);
    if( ALGO_RET_OK != op_code)
    {
        ProtoWarnLog("Get algo param failed\n");
        construct_cmd_response_without_data(p_in_frame, (PROTO_CMD_MORPHAI_ERROR_CODE_BASE + op_code), p_out_frame);
        return PROTO_PROCESS_FAIL;
    }

    ProtoWarnLog("Get algo param OK\n");
    DeviceHexDump(out_data.data(), std::min((uint32_t)128, (uint32_t)out_data.size()) , "<=== Get ALG Result:\n");
    construct_cmd_response_with_data(p_in_frame, PROTO_CMD_PROC_OK, out_data, p_out_frame);
    return PROTO_PROCESS_OK;
}

int32_t RadianceProtocolHandler::handle_algo_AI_input_image_type_write(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame)
{
    std::shared_ptr<AlgorithmWrapper> p_algo_handle_ = p_device_bridge_->p_algo_handle_;
    if ((p_algo_handle_== NULL) || WRAPPER_RET_OK != p_algo_handle_->initialized_ok())
    {
        ProtoWarnLog("Algorithm AI initialization has failed\n");
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_MORPHAI_LIBRARY_NOT_PRESENT, p_out_frame);
        return PROTO_PROCESS_FAIL; 
    }
    if(p_in_frame->data.size() != 2)
    {
        ProtoWarnLog("Command length:%lu is error\n", p_in_frame->data.size());
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_VALID_DATA_LENGTH_ERROR, p_out_frame);
        return PROTO_PROCESS_FAIL;
    }

    uint8_t data_type = p_in_frame->data[0];
    uint8_t state     = p_in_frame->data[1]?true:false;
    ProtoInfoLog("Set AI data:%d enable state:%d\n", data_type, state);
    if(data_type>=ALGO_MAX_RGB_FRAME || data_type <= 0)
    {
        ProtoWarnLog("Set data type = %d is errorr\n", data_type);
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_CONTENT_NOT_SUPPORTED, p_out_frame);
        return PROTO_PROCESS_FAIL;
    }
    if(WRAPPER_RET_OK != p_device_bridge_->set_ai_input_image_type(static_cast<AlgoInputFrameType>(data_type), state))
    {
        ProtoWarnLog("Set data type process has error\n");
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_CONTENT_NOT_SUPPORTED, p_out_frame);
        return PROTO_PROCESS_OK;
    }
    construct_cmd_response_without_data(p_in_frame, PROTO_CMD_PROC_OK, p_out_frame);
    return PROTO_PROCESS_OK;
}

int32_t RadianceProtocolHandler::handle_algo_AI_input_image_type_read(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame)
{
    std::shared_ptr<AlgorithmWrapper> p_algo_handle_ = p_device_bridge_->p_algo_handle_;
    if ((p_algo_handle_== NULL) || WRAPPER_RET_OK != p_algo_handle_->initialized_ok())
    {
        ProtoWarnLog("Algorithm AI initialization has failed\n");
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_MORPHAI_LIBRARY_NOT_PRESENT, p_out_frame);
        return PROTO_PROCESS_FAIL; 
    }
    if(p_in_frame->data.size() != 1)
    {
        ProtoWarnLog("Command length:%lu is error\n", p_in_frame->data.size());
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_VALID_DATA_LENGTH_ERROR, p_out_frame);
        return PROTO_PROCESS_FAIL;
    }

    uint8_t data_type = p_in_frame->data[0];
    if(data_type>=ALGO_MAX_RGB_FRAME || data_type <= 0)
    {
        ProtoWarnLog("Get AI data type = %d is errorr\n", data_type);
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_CONTENT_NOT_SUPPORTED, p_out_frame);
        return PROTO_PROCESS_FAIL;
    }
    uint8_t enable = 0;
    if(WRAPPER_RET_OK != p_device_bridge_->get_ai_input_image_type(AlgoInputFrameType(data_type), &enable))
    {
        ProtoWarnLog("Get data type process has error\n");
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_CONTENT_NOT_SUPPORTED, p_out_frame);
        return PROTO_PROCESS_OK;
    }
    ProtoInfoLog("Get AI data type:%d, enabled:%d \n", data_type, enable);
    std::vector<uint8_t> out_data;
    out_data.assign(2, 0);
    out_data[0] = data_type;
    out_data[1] = enable;
    construct_cmd_response_with_data(p_in_frame, PROTO_CMD_PROC_OK, out_data, p_out_frame);
    return PROTO_PROCESS_OK;
}

int32_t RadianceProtocolHandler::handle_algo_AI_work_mode_write(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame)
{
    std::shared_ptr<AlgorithmWrapper> p_algo_handle_ = p_device_bridge_->p_algo_handle_;
    if ((p_algo_handle_== NULL) || WRAPPER_RET_OK != p_algo_handle_->initialized_ok())
    {
        ProtoWarnLog("Algorithm AI initialization has failed\n");
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_MORPHAI_LIBRARY_NOT_PRESENT, p_out_frame);
        return PROTO_PROCESS_FAIL; 
    }
    if(p_in_frame->data.size() != 1)
    {
        ProtoWarnLog("Command length:%lu is error\n", p_in_frame->data.size());
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_VALID_DATA_LENGTH_ERROR, p_out_frame);
        return PROTO_PROCESS_FAIL;
    }

    uint8_t work_mode = p_in_frame->data[0];
    ProtoInfoLog("Set AI work mode:%d\n", work_mode);
    if((work_mode>=ALGO_WORK_MODE_MAX))
    {
        ProtoWarnLog("AI work mode = %d is error\n", work_mode);
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_CONTENT_NOT_SUPPORTED, p_out_frame);
        return PROTO_PROCESS_FAIL;
    }
    if(RET_ERROR == p_device_bridge_->set_ai_work_mode(static_cast<AlgoWorkMode>(work_mode)))
    {
        ProtoWarnLog("Set AI work mode has error\n");
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_CONTENT_NOT_SUPPORTED, p_out_frame);
        return PROTO_PROCESS_OK;
    }
    construct_cmd_response_without_data(p_in_frame, PROTO_CMD_PROC_OK, p_out_frame);
    return PROTO_PROCESS_OK;
}

int32_t RadianceProtocolHandler::handle_algo_AI_work_mode_read(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame)
{
    std::shared_ptr<AlgorithmWrapper> p_algo_handle_ = p_device_bridge_->p_algo_handle_;
    if ((p_algo_handle_== NULL) || WRAPPER_RET_OK != p_algo_handle_->initialized_ok())
    {
        ProtoWarnLog("Algorithm AI initialization has failed\n");
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_MORPHAI_LIBRARY_NOT_PRESENT, p_out_frame);
        return PROTO_PROCESS_FAIL; 
    }
    if(p_in_frame->data.size() != 0)
    {
        ProtoWarnLog("Command length:%lu is error\n", p_in_frame->data.size());
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_VALID_DATA_LENGTH_ERROR, p_out_frame);
        return PROTO_PROCESS_FAIL;
    }
    AlgoWorkMode mode;
    if(RET_ERROR == p_device_bridge_->get_ai_work_mode(&mode))
    {
        ProtoWarnLog("Get AI work mode has error\n");
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_CONTENT_NOT_SUPPORTED, p_out_frame);
        return PROTO_PROCESS_OK;
    }
    ProtoWarnLog("Get AI work mode = %d \n", mode);
    std::vector<uint8_t> out_data;
    out_data.assign(1, 0);
    out_data[0] = mode;
    construct_cmd_response_with_data(p_in_frame, PROTO_CMD_PROC_OK, out_data, p_out_frame);
    return PROTO_PROCESS_OK;
}

int32_t RadianceProtocolHandler::handle_algo_AI_trigger_write(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame)
{
    std::shared_ptr<AlgorithmWrapper> p_algo_handle_ = p_device_bridge_->p_algo_handle_;
    if ((p_algo_handle_== NULL) || WRAPPER_RET_OK != p_algo_handle_->initialized_ok())
    {
        ProtoWarnLog("Algorithm AI initialization has failed\n");
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_MORPHAI_LIBRARY_NOT_PRESENT, p_out_frame);
        return PROTO_PROCESS_FAIL; 
    }
    ProtoInfoLog("Trigger AI signal has arrived\n");
    if(WRAPPER_RET_OK != p_algo_handle_->set_trigger_signal())
    {
        ProtoWarnLog("Trigger AI has error\n");
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_CONTENT_NOT_SUPPORTED, p_out_frame);
        return PROTO_PROCESS_OK;
    }
    construct_cmd_response_without_data(p_in_frame, PROTO_CMD_PROC_OK, p_out_frame);
    return PROTO_PROCESS_OK;
}

int32_t RadianceProtocolHandler::handle_algo_AI_data_control_write(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame)
{
    std::shared_ptr<AlgorithmWrapper> p_algo_handle_ = p_device_bridge_->p_algo_handle_;
    std::shared_ptr<DeviceConfig> p_device_config_   = p_device_bridge_->p_device_config_;
    if(p_in_frame->data.size() != 2)
    {
        ProtoInfoLog("Command length:%lu is error\n", p_in_frame->data.size());
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_VALID_DATA_LENGTH_ERROR, p_out_frame);
        return PROTO_PROCESS_FAIL;
    }
    uint8_t data_type = p_in_frame->data[0];
    uint8_t state     = p_in_frame->data[1];
    ProtoInfoLog("set data:%d enable state:%d\n", data_type, state);
    if(RET_ERROR == p_device_config_->set_ai_spec_data_enabled_state(data_type, state))
    {
        ProtoWarnLog("Enable process has error\n");
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_CONTENT_NOT_SUPPORTED, p_out_frame);
        return PROTO_PROCESS_OK;
    }
    construct_cmd_response_without_data(p_in_frame, PROTO_CMD_PROC_OK, p_out_frame);
    return PROTO_PROCESS_OK;
}

int32_t RadianceProtocolHandler::handle_algo_AI_data_control_read(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame)
{
    std::shared_ptr<AlgorithmWrapper> p_algo_handle_ = p_device_bridge_->p_algo_handle_;
    std::shared_ptr<DeviceConfig> p_device_config_   = p_device_bridge_->p_device_config_;
    if(p_in_frame->data.size() != 1)
    {
        ProtoInfoLog("Command length:%lu is error\n", p_in_frame->data.size());
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_VALID_DATA_LENGTH_ERROR, p_out_frame);
        return PROTO_PROCESS_FAIL;
    }
    uint8_t data_type = p_in_frame->data[0];
    uint8_t state = 0;
    std::vector<uint8_t> out_data;
    out_data.assign(2, 0);
    p_device_config_->get_ai_spec_data_enabled_state(data_type, state);
    ProtoInfoLog("get data:%d enable state:%d\n", data_type, state);

    out_data[0] = data_type;
    out_data[1] = state;
    construct_cmd_response_with_data(p_in_frame, PROTO_CMD_PROC_OK, out_data, p_out_frame);
    return PROTO_PROCESS_OK;
}

int32_t RadianceProtocolHandler::is_command_id_in_async_whitelist(uint16_t command_id)
{
    common_whitelist_cmd_id_vec_ = {HEART_BEAT_READ};

    for(auto &id : common_whitelist_cmd_id_vec_)
    {
        if(id == command_id)
        {
            return RET_OK;
        }
    }
    for(auto &id : spec_whitelist_cmd_id_vec_)
    {
        if(id == command_id)
        {
            return RET_OK;
        }
    }

    return RET_ERROR;
}


int32_t RadianceProtocolHandler::wait_async_task_finished(uint32_t max_wait_ms)
{
    int32_t ret = RET_OK;

    uint64_t start_wait_time = __MY_MONO_TIMESTAMP__;
    /*Wait 100ms once time until the start_wait_time becomes false*/
    while (async_task_slot_.task_running)
    {
        if(__MY_MONO_TIMESTAMP__ < (start_wait_time + max_wait_ms))
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        else
        {
            ret = RET_TIMEOUT;
            break;
        }
    }
    return ret;
}