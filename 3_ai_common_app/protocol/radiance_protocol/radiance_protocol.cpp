#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <poll.h>
#include <errno.h>

#include <string>

#include "radiance_protocol.h"
#include "log/device_log.h"
#include "misc/misc_func.h"


RadianceProtocol::RadianceProtocol()
{

}

RadianceProtocol::~RadianceProtocol()
{

}

uint8_t RadianceProtocol::check_cmd_id(uint16_t command_id )
{
    return 1;
}

uint8_t RadianceProtocol::check_cmd_frame_length(uint32_t frame_length )
{
    if(frame_length <= BASE_PROTOCOL_MAX_VALID_FRAME_SIZE)
    {
        return 1;
    }
    return 0;
}

uint8_t RadianceProtocol::checksum(uint8_t *p_data, int32_t len )
{
    uint8_t cs = 0;
    while(len-- > 0)
    {
        cs += p_data[len];
    }

    return cs;
}

int32_t RadianceProtocol::parse_cmd_request()
{
    uint8_t start_tag1      = FRAME_START_TAG1;
    uint8_t start_tag2      = FRAME_START_TAG2;
    uint8_t start_tag3      = FRAME_START_TAG3;
    uint8_t start_tag4      = FRAME_START_TAG4;
    uint8_t *p_in_msg_buffer = frame_data_buf_;
    int32_t in_msg_len       = frame_data_len_;
    int32_t msg_shell_len    = 10;
    int32_t msg_index = 0;

    int32_t start_index = -1;
    int32_t end_index   = -1;

    class ProtocolFrame proto_frame;
    
    msg_index      = 0;
    int32_t find_compat_frame_flag = PROTO_PARSE_ERROR;
    while(1)
    {
        start_index = -1;   
        end_index   = -1;   
        for (; msg_index <= in_msg_len - msg_shell_len; msg_index++)
        {
            uint8_t tmp_start_tag[4];
            tmp_start_tag[0] = p_in_msg_buffer[msg_index+0];
            tmp_start_tag[1] = p_in_msg_buffer[msg_index+1];
            tmp_start_tag[2] = p_in_msg_buffer[msg_index+2];
            tmp_start_tag[3] = p_in_msg_buffer[msg_index+3];

            uint16_t tmp_command_id = p_in_msg_buffer[msg_index+4] | (p_in_msg_buffer[msg_index+5] << 8);
            uint32_t tmp_valid_data_length = *((uint16_t *)&p_in_msg_buffer[msg_index+6]);
            uint8_t tmp_frame_number = p_in_msg_buffer[msg_index + 8];
            ProtoDebugLog("parse index:%d command_id 0x%02X valid_data_length %d  frame_number %d \n", msg_index, tmp_command_id, tmp_valid_data_length, tmp_frame_number);
            if (   (tmp_start_tag[0] == start_tag1)
                && (tmp_start_tag[1] == start_tag2)
                && (tmp_start_tag[2] == start_tag3)
                && (tmp_start_tag[3] == start_tag4)
                && (check_cmd_id(tmp_command_id)) 
                && (check_cmd_frame_length(tmp_valid_data_length))
                )
            {
                ProtoDebugLog("begin to check length if it is enough\n");
                start_index = msg_index;
                int32_t complete_msg_len = msg_shell_len + tmp_valid_data_length;
                if (msg_index + complete_msg_len <= in_msg_len)
                {
                    uint8_t tmp_frame_cs = p_in_msg_buffer[msg_index + complete_msg_len - 1];
                    uint8_t cal_msg_cs = checksum(&p_in_msg_buffer[msg_index], complete_msg_len - 1);
                    ProtoDebugLog("get tmp_frame_cs:%d cal_msg_cs %d complete_msg_len %d\n", tmp_frame_cs, cal_msg_cs, complete_msg_len);
                    if(tmp_frame_cs == cal_msg_cs)
                    {
                        end_index   = start_index + complete_msg_len;
                        proto_frame.start_tag[0] = tmp_start_tag[0];
                        proto_frame.start_tag[1] = tmp_start_tag[1];
                        proto_frame.start_tag[2] = tmp_start_tag[2];
                        proto_frame.start_tag[3] = tmp_start_tag[3];

                        proto_frame.command_id   = tmp_command_id;
                        proto_frame.frame_number = tmp_frame_number;
                        proto_frame.checksum     = tmp_frame_cs;
                        proto_frame.data.clear();
                        if(tmp_valid_data_length > 0)
                        {
                            proto_frame.data.assign(tmp_valid_data_length, 0);
                            uint8_t *p_valid_data = &p_in_msg_buffer[msg_index + 9];
                            memcpy(proto_frame.data.data(),  p_valid_data, tmp_valid_data_length);
                        }
                        proto_frame_vec_.push_back(std::move(proto_frame));
                        //the frame length validity should be check
                        find_compat_frame_flag = PROTO_PARSE_OK;
                        break;
                    }
                }
                else
                {
                    ///frame is not complete, waiting for get new message
                    ProtoDebugLog("frame is not complete, waiting for get new message\n");
                    break;
                }
            }
        }
        ///The start tag is not found
        if (start_index < 0)
        {
            break;
        }
        ///The start tag has been found,but not complete
        if (start_index>=0 && end_index<0)
        {
            break;
        }
        if (start_index>=0 && end_index>=0)
        {
            msg_index = end_index;
            break; //get one frame once
        }
    }
    if(msg_index > 0)
    {
        frame_data_len_ = in_msg_len - msg_index;
        memmove(&p_in_msg_buffer[0], &p_in_msg_buffer[msg_index], frame_data_len_);
    }
    return (find_compat_frame_flag);
}

int32_t RadianceProtocol::process_frame(uint8_t *p_in_data, int32_t in_data_len, 
                                    uint8_t *p_out_data, int32_t *p_out_data_len, int32_t out_data_buffer_size)
{
    (*p_out_data_len) = 0; /*Set out length to 0*/
    if(in_data_len <= 0)
    {
        in_data_len = 0;
    }
    if (frame_data_len_ + in_data_len > BASE_PROTOCOL_BUFFER_SIZE)
    {
        frame_data_len_ = 0;
    }
    memcpy(&frame_data_buf_[frame_data_len_], p_in_data, in_data_len);
    frame_data_len_ += in_data_len;
    if(in_data_len > 0)
    {
        ProtoDebugLog("get data len %d, total len %d \n", in_data_len, frame_data_len_);
        //DeviceHexDump(p_in_data, in_data_len, "socket recv:\n");
    }

    proto_frame_vec_.clear();
    int32_t par_ret = parse_cmd_request();
    if(par_ret == PROTO_PARSE_ERROR)
    {
        return PROTO_PARSE_ERROR;
    }
    if( (proto_frame_vec_.size() < 0) || (proto_frame_vec_.size() > 1))
    {
        return PROTO_PARSE_ERROR;
    }
    ProtocolFrame out_frame;
    ProtocolFrame input_frame = proto_frame_vec_.front();
    proto_frame_vec_.pop_front();

    //ProtoInfoLog("parse sock command id:0x%02X ok\n", input_frame.command_id);
    if(input_frame.command_id != HEART_BEAT_READ)
    {
        dump_protocol_frame(&input_frame, std::string("Request <--"));
    }

    process_request (&input_frame, &out_frame);

    if(out_frame.command_id)
    {
        encode_cmd_reponse(&out_frame, p_out_data, p_out_data_len, out_data_buffer_size);
    }

    if(out_frame.command_id != HEART_BEAT_READ)
    {
        dump_protocol_frame(&out_frame, std::string("Response -->"));
    }

    // ProtoInfoLog("encode response frame length:%d ok\n", (*p_out_data_len));
    // DeviceHexDump(p_out_data, std::min(100, (*p_out_data_len)), "socket send:\n");
    return PROTO_PARSE_OK;
}

int32_t RadianceProtocol::encode_cmd_reponse(ProtocolFrame *p_out_frame, uint8_t *p_out_data, int32_t *p_out_data_len, uint32_t out_data_buffer_size)
{
    if(p_out_frame->data.size() + 10 > out_data_buffer_size)
    {
        return PROTO_ENCODE_ERROR;
    }
    int32_t data_index = 0;
    p_out_data[data_index ++] = p_out_frame->start_tag[0];
    p_out_data[data_index ++] = p_out_frame->start_tag[1];
    p_out_data[data_index ++] = p_out_frame->start_tag[2];
    p_out_data[data_index ++] = p_out_frame->start_tag[3];

    p_out_data[data_index++] = p_out_frame->command_id & 0xff;
    p_out_data[data_index++] = (p_out_frame->command_id>>8) & 0xff;

    uint16_t valid_data_length = p_out_frame->data.size();
    *((uint16_t *)(&p_out_data[data_index])) = valid_data_length;
    data_index += sizeof(uint16_t);

    p_out_data[data_index++] = p_out_frame->frame_number;
    p_out_data[data_index++] = p_out_frame->error_code;
    if(valid_data_length > 0)
    {
        memcpy(&p_out_data[data_index], p_out_frame->data.data(), valid_data_length);
        data_index += valid_data_length;
    }

    p_out_data[data_index] = checksum(p_out_data, data_index);
    data_index ++;

    (*p_out_data_len) = data_index;
    return PROTO_ENCODE_OK;
}

void RadianceProtocol::reset()
{
    frame_data_len_ = 0;
}

void RadianceProtocol::register_cmd_handler(uint16_t cmd_id, CommandHandlerFunc p_cmd_handle_func)
{
    command_handler_pool_[cmd_id] = p_cmd_handle_func;
}

void RadianceProtocol::unregister_cmd_handler(uint16_t cmd_id)
{
    //
}

int32_t RadianceProtocol::is_command_id_in_async_whitelist(uint16_t command_id)
{
    return RET_OK;
}

int32_t RadianceProtocol::is_async_task_completed(uint16_t command_id, ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame)
{
    if(RET_OK == is_command_id_in_async_whitelist(command_id) )
    {
        return RET_OK;
    }
    if(async_task_slot_.task_running)
    {
        my_msleep(1400);
        ProtoWarnLog("Unable to handle the command ID:0x%02X, because of the last one has not completed\n", command_id);
        construct_cmd_response_without_data(p_in_frame, PROTO_CMD_LAST_PROCESS_HAS_NOT_COMPLETED, p_out_frame);
        return RET_ERROR;
    }
    return RET_OK;
}

int32_t RadianceProtocol::process_request(ProtocolFrame *p_in_frame, ProtocolFrame *p_out_frame)
{
    auto command_id = p_in_frame->command_id;
    auto it = command_handler_pool_.find(command_id);
    if(it != command_handler_pool_.end())
    {
        if(RET_ERROR == is_async_task_completed(command_id, p_in_frame, p_out_frame))
        {
            return PROTO_PROCESS_FAIL;
        }
        //ProtoInfoLog("handle command id:0x%02X \n", protocol_sock_p->command_id);
        auto &func = it->second;
        int32_t handle_ret = func(p_in_frame, p_out_frame);
        return handle_ret;
    }
    ProtoWarnLog("Get an unknown command ID:0x%02X\n", command_id);
    construct_cmd_response_without_data(p_in_frame, PROTO_CMD_NOT_SUPPORTED, p_out_frame);
    return PROTO_PROCESS_OK;
}

void RadianceProtocol::construct_cmd_response_without_data(ProtocolFrame *p_in_frame, uint8_t error_code, ProtocolFrame *p_out_frame)
{
    memcpy(p_out_frame->start_tag, p_in_frame->start_tag, sizeof(p_in_frame->start_tag));
    p_out_frame->command_id   = p_in_frame->command_id;
    p_out_frame->frame_number = p_in_frame->frame_number;
    p_out_frame->data.clear();
    p_out_frame->error_code = error_code;
    p_out_frame->checksum = 0x00;
}

void RadianceProtocol::construct_cmd_response_with_data(ProtocolFrame *p_in_frame, uint8_t error_code, std::vector<uint8_t> &data, ProtocolFrame *p_out_frame)
{
    memcpy(p_out_frame->start_tag, p_in_frame->start_tag, sizeof(p_in_frame->start_tag));
    p_out_frame->command_id   = p_in_frame->command_id;
    p_out_frame->frame_number = p_in_frame->frame_number;
    p_out_frame->data = data;
    p_out_frame->error_code = error_code;
    p_out_frame->checksum = 0x00;
}

uint8_t RadianceProtocol::get_rgb_image_type_id(void *p_rgb_frame)
{
    ProtoWarnLog("this is test function, check it again \n");
    return INVALID_TYPE_ID;
}

uint8_t RadianceProtocol::get_tof_image_type_id(bool depth_enabled, bool ir_enabled, bool confid_enabled)
{
    ProtoWarnLog("this is test function, check it again \n");
    return INVALID_TYPE_ID;
}

int32_t RadianceProtocol::encode_data_frame(void *p_comb_frame, uint8_t *p_out_buffer, uint32_t *p_out_len, uint32_t buffer_size)
{
    ProtoWarnLog("this is test function, check it again \n");
    return PROTO_PROCESS_OK;
}

void RadianceProtocol::dump_protocol_frame(ProtocolFrame *p_frame, std::string &&tag)
{
    if(p_frame->error_code)
    {
        ProtoInfoLog("%s:\n", tag.c_str());
        ProtoInfoLog("Start tag    : 0x%02X 0x%02X 0x%02X 0x%02X\n", p_frame->start_tag[0], p_frame->start_tag[1], p_frame->start_tag[2], p_frame->start_tag[3]);
        ProtoInfoLog("Command ID   : 0x%02X 0x%02X\n", p_frame->command_id&0xff, (p_frame->command_id>>8)&0xff );
        uint16_t valid_data_size = p_frame->data.size();
        ProtoInfoLog("Data size    : 0x%02X 0x%02X (%d)\n", valid_data_size&0xff, (valid_data_size>>8)&0xff, valid_data_size);
        ProtoInfoLog("Frame number : 0x%02X \n", p_frame->frame_number);
        ProtoInfoLog("Error code   : 0x%02X \n", p_frame->error_code);
        DeviceHexDump((uint8_t *)&p_frame->data[0], std::min(valid_data_size, (uint16_t)10), "Data Segment:\n");
    }
}