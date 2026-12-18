#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <thread>
#include <fcntl.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/mount.h>
#include <mtd/mtd-user.h>
#include <errno.h>
#include <getopt.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <net/if.h>
#include <netinet/tcp.h>
#include <linux/watchdog.h>
#include <dirent.h>
#include <sys/stat.h>

#include <cinttypes>

#include <fstream>
#include <iostream>

#include "device_config.h"
#include "log/device_log.h"
#include "misc/misc_func.h"
#include "json/json.h"
#include "file/file_common_op.h"


namespace DeviceConfigPublic
{
int32_t json_config_open(std::string json_file_path)
{
    FILE* file = fopen(json_file_path.data(), "rb+");
    if (!file)
    {
        ConfigInfoLog("Open the file:%s failed\n", json_file_path.data());
        return RET_ERROR;
    }
    fclose(file);
    return RET_OK;
}

int32_t json_config_read_data(std::string json_file_path)
{
    std::ifstream ifs_conf;
    ifs_conf.open(json_file_path);
    Json::Value  json_root_node;
    Json::String errors;
    Json::CharReaderBuilder builder;
    if (ifs_conf) 
    {
        if (!Json::parseFromStream(builder, ifs_conf, &json_root_node, &errors)) 
        {
            ConfigInfoLog("Parse json error:%s for the input file:%s\n", errors.c_str(), json_file_path.c_str());
            return RET_ERROR;
        }
    }
    else
    {
        ConfigInfoLog("Read json error for the input file:%s\n", json_file_path.c_str());
        return RET_ERROR;
    }
    return RET_OK;
}

int32_t json_config_check_file_format(std::string json_file_path)
{
    return (json_config_read_data(json_file_path));
}

int32_t json_config_check_file_integrity(std::string json_file_path)
{
    return RET_OK;
}

int32_t json_config_check_file_validity(std::string json_file_path)
{
    if(json_config_read_data(json_file_path) < 0)
    {
        return RET_ERROR;
    }

    return RET_OK;
}

static int32_t open_json_file(std::string file_path, Json::Value &json_root_node)
{
    std::ifstream ifs_conf;
    ifs_conf.open(file_path);
    Json::String errors;
    Json::CharReaderBuilder builder;
    if (ifs_conf) 
    {
        if (!Json::parseFromStream(builder, ifs_conf, &json_root_node, &errors)) 
        {
            ConfigInfoLog("Parse json file:%s failed, error:%s\n", file_path.c_str(), errors.c_str());
            return RET_ERROR;
        }
    }
    else
    {
        ConfigInfoLog("Read json error,input file:%s\n", file_path.c_str());
        return RET_ERROR;  
    }
    return RET_OK;
}

static int32_t write_json_file(std::string file_path, Json::Value &json_root_node, Json::String &format_string)
{
    Json::StreamWriterBuilder sw;
    // format_string = Json::writeString(sw, json_root_node);
    format_string = Json::writeBeautifulString(sw, json_root_node);

    FILE* fout = fopen(file_path.data(), "w+");
    if (!fout)
    {
        ConfigInfoLog("Failed to write file:%s\n", file_path.c_str());
        return RET_ERROR;
    }
    int32_t cur_fd_flag = 0;
    if((cur_fd_flag=fcntl(fileno(fout), F_GETFD)) >= 0)
    {
        cur_fd_flag |= FD_CLOEXEC;
        fcntl(fileno(fout), F_SETFD, cur_fd_flag);
    }
    fprintf(fout, "%s\n", format_string.c_str());
    fflush(fout);
    fsync(fileno(fout));
    fclose(fout);
    return RET_OK;
}

} //namespace DeviceConfigPublic


DeviceConfig::DeviceConfig()
{
    files_root_path_  = get_exe_path() +"/../config/";
    config_file_name_ = "config.json";
    config_file_path_ = files_root_path_ + config_file_name_;
    input_data_enable_map_[AlgoInputFrameType::ALGO_DEPTH_FRAME] = false;
    input_data_enable_map_[AlgoInputFrameType::ALGO_IR_FRAME] = false;
    input_data_enable_map_[AlgoInputFrameType::ALGO_RGB_FRAME] = false;
    input_data_enable_map_[AlgoInputFrameType::ALGO_TRANSFORMED_DEPTH_FRAME] = false;
    input_data_enable_map_[AlgoInputFrameType::ALGO_TRANSFORMED_RGB_FRAME] = false;
    read_config_file();
    parse_all_config();
}

DeviceConfig::~DeviceConfig()
{
    //
}

int32_t DeviceConfig::read_config_file(void)
{
    JSONCPP_STRING errs;
    Json::CharReaderBuilder builder;

    if (access(config_file_path_.c_str(), F_OK) < 0)
    {
        ConfigWarnLog("Access file %s error\n", config_file_path_.c_str());
        return RET_ERROR;
    }

    std::ifstream ifs1;
    ifs1.open(config_file_path_);

    if (ifs1) 
    {
        if (!Json::parseFromStream(builder, ifs1, &config_root_json_, &errs)) 
        {
            ConfigWarnLog("Parsing file error=%s\n", errs.c_str());
            return RET_ERROR;
        }
    }
    else 
    {
        ConfigWarnLog("Open file=%s failed\n", config_file_path_.c_str());
        return RET_ERROR;
    }
    return RET_OK;
}


int32_t DeviceConfig::parse_all_config(void)
{
    parse_supported_image();
    if (p_input_data_list_ != NULL && p_input_data_list_->size()>0)
    {
        input_data_enable_map_[AlgoInputFrameType::ALGO_DEPTH_FRAME] = false;
        input_data_enable_map_[AlgoInputFrameType::ALGO_IR_FRAME] = false;
        input_data_enable_map_[AlgoInputFrameType::ALGO_RGB_FRAME] = false;
        input_data_enable_map_[AlgoInputFrameType::ALGO_TRANSFORMED_DEPTH_FRAME] = false;
        input_data_enable_map_[AlgoInputFrameType::ALGO_TRANSFORMED_RGB_FRAME] = false;
        for (auto &data_type : *(p_input_data_list_))
        {
            set_ai_spec_data_enabled_state(data_type,true);
        }        
    }    
    parse_ai_woke_mode();    
    parse_ai_state();
    return RET_OK;
}

void DeviceConfig::parse_supported_image(void)
{
    if (config_root_json_.isMember("AINN") && config_root_json_["AINN"].size() > 0)
    {
        Json::Value MorphAI_value = config_root_json_["AINN"];

        if(MorphAI_value.isMember("InputFrameType"))
        {
            if(!MorphAI_value["InputFrameType"].isArray())
            {
                ConfigErrorLog("The InputFrameType is not array\n");
                return;
            }
            p_input_data_list_ = std::shared_ptr<std::vector<AlgoInputFrameType>>(new std::vector<AlgoInputFrameType>());
            for(auto &value: MorphAI_value["InputFrameType"])
            {
                if (value.isConvertibleTo(Json::stringValue))
                {
                    std::string frame_name = value.asString();
                    ConfigInfoLog("Get an input algorithm image value:%s\n", frame_name.c_str());
                    if(frame_name == "Depth")
                    {
                        p_input_data_list_->push_back(ALGO_DEPTH_FRAME);
                    }
                    else if(frame_name == "IR")
                    {
                        p_input_data_list_->push_back(ALGO_IR_FRAME);
                    }
                    else if(frame_name == "Color")
                    {
                        p_input_data_list_->push_back(ALGO_RGB_FRAME);
                    }
                    else if(frame_name == "TransformedDepth")
                    {
                        p_input_data_list_->push_back(ALGO_TRANSFORMED_DEPTH_FRAME);
                    }
                    else if(frame_name == "TransformedColor")
                    {
                        p_input_data_list_->push_back(ALGO_TRANSFORMED_RGB_FRAME);
                    }
                    else
                    {
                        ConfigWarnLog("Get an unknown frame:[%s], skip it\n", frame_name.c_str());
                    }
                }
            }
        }
        else
        {
            ConfigWarnLog("Did not find the InputFrameType item, skip it\n");
        }
    }
    else
    {
        ConfigWarnLog("Did not find the MorphAI item, skip it\n");
    }
    
}

void DeviceConfig::parse_ai_woke_mode(void) 
{
    if (config_root_json_.isMember("AINN") && config_root_json_["AINN"].size() > 0)
    {
        Json::Value MorphAI_value = config_root_json_["AINN"];
        if(MorphAI_value.isMember("AIModuleMode") 
        && (MorphAI_value["AIModuleMode"].isConvertibleTo(Json::stringValue))
        
        )
        {
            std::string value = MorphAI_value["AIModuleMode"].asString();
            if(value == "ContinuousRunMode")
            {
                active_mode_ = ALGO_CONTINUOUS_RUN_MODE;
            }
            else if(value == "SingleRunMode")
            {
                active_mode_ = ALGO_SINGLE_RUN_MODE;
            }
            else if (value == "SingleReportMode")
            {
                active_mode_ = ALGO_SINGLE_REPORT_MODE;
            }
            else
            {
                active_mode_ = ALGO_CONTINUOUS_RUN_MODE;
            }
        }
        else
        {
            ConfigWarnLog("Did not find the AIModuleMode item, skip it\n");
        }
    }
    else
    {
        ConfigWarnLog("Did not find the MorphAI item, skip it\n");
    }
}

void DeviceConfig::parse_ai_state(void) 
{
        if (config_root_json_.isMember("AINN") && config_root_json_["AINN"].size() > 0)
    {
        Json::Value MorphAI_value = config_root_json_["AINN"];
        if(MorphAI_value.isMember("Enable")
            && (MorphAI_value["Enable"].isConvertibleTo(Json::booleanValue))
        )
        {
            ai_state_ = MorphAI_value["Enable"].asBool();
        }
        else
        {
            ConfigWarnLog("Did not find the Enable item in MorphAI section, skip it\n");
        }
    }
    else
    {
        ConfigWarnLog("Did not find the MorphAI item, skip it\n");
    }
}

std::string DeviceConfig::get_root_path(void)
{
    return files_root_path_;
}

std::string DeviceConfig::get_config_file_name(void)
{
    return config_file_name_;
}

int32_t DeviceConfig::set_ai_spec_data_enabled_state(uint8_t spec_data, uint8_t state)
{
    if (spec_data >= ALGO_MAX_RGB_FRAME)
    {
        return RET_ERROR;
    }  
    input_data_enable_map_[(AlgoInputFrameType)spec_data] = state;
    update_ai_spec_data_to_json_file();    
    return RET_OK;
}

int32_t DeviceConfig::get_ai_spec_data_enabled_state(uint8_t spec_data, uint8_t &state)
{
    if (spec_data >= ALGO_MAX_RGB_FRAME)
    {
        return RET_ERROR;
    }    
    state = input_data_enable_map_[(AlgoInputFrameType)spec_data];
    return RET_OK;
}

bool DeviceConfig::is_ai_spec_data_enabled_state_on(uint8_t spec_data)
{
    if (spec_data >= ALGO_MAX_RGB_FRAME)
    {
        return false;
    }    
    if (input_data_enable_map_[(AlgoInputFrameType)spec_data])
    {
        return true;
    }    
    return false;
}

int32_t DeviceConfig::update_ai_spec_data_to_json_file()
{
    if(confirm_file_name(files_root_path_.data(), config_file_name_.data()) < 0)
    {
        std::string touch = "touch "+config_file_path_;
        __SYSTEM_CALL__(touch.data());
    }
    Json::Value  json_root_node;
    if(DeviceConfigPublic::open_json_file(config_file_path_, json_root_node) != RET_OK)
    {
        // return RET_ERROR;
    }
    Json::Value  json_max_depth_node(Json::arrayValue);
    if (input_data_enable_map_[ALGO_DEPTH_FRAME])
    {        
        json_max_depth_node.append("Depth");
    }
    if (input_data_enable_map_[ALGO_IR_FRAME])
    {
        json_max_depth_node.append("IR");
    }
    if (input_data_enable_map_[ALGO_RGB_FRAME])
    {
        json_max_depth_node.append("Color");
    }
    if (input_data_enable_map_[ALGO_TRANSFORMED_DEPTH_FRAME])
    {
        json_max_depth_node.append("TransformedDepth");
    }
    if (input_data_enable_map_[ALGO_TRANSFORMED_RGB_FRAME])
    {
        json_max_depth_node.append("TransformedColor");
    }
    json_root_node["AINN"]["InputFrameType"] = json_max_depth_node;
    Json::String body_msg;
    DeviceConfigPublic::write_json_file(config_file_path_, json_root_node, body_msg);
    ConfigInfoLog("Write file:\n %s\n", body_msg.c_str());
    return RET_OK;
}

int32_t DeviceConfig::get_ai_work_mode(AlgoWorkMode *mode)
{
    *mode = active_mode_;
    return RET_OK;
}

int32_t DeviceConfig::set_ai_work_mode(AlgoWorkMode mode)
{
    if (mode >= ALGO_WORK_MODE_MAX)
    {
        return RET_ERROR;
    }
    
    active_mode_ = mode;
    update_ai_work_mode_data_to_json_file();
    return RET_OK;
}

int32_t DeviceConfig::update_ai_work_mode_data_to_json_file()
{
    if(confirm_file_name(files_root_path_.data(), config_file_name_.data()) < 0)
    {
        std::string touch = "touch "+config_file_path_;
        __SYSTEM_CALL__(touch.data());
    }
    Json::Value  json_root_node;
    if(DeviceConfigPublic::open_json_file(config_file_path_, json_root_node) != RET_OK)
    {
        // return RET_ERROR;
    }
    switch (active_mode_)
    {
    case ALGO_CONTINUOUS_RUN_MODE:
        json_root_node["AINN"]["AIModuleMode"] = "ContinuousRunMode";
        break;
        case ALGO_SINGLE_RUN_MODE:
        json_root_node["AINN"]["AIModuleMode"] = "SingleRunMode";
        break;
        case ALGO_SINGLE_REPORT_MODE:
        json_root_node["AINN"]["AIModuleMode"] = "SingleReportMode";
        break;
    default:
        break;
    }
    Json::String body_msg;
    DeviceConfigPublic::write_json_file(config_file_path_, json_root_node, body_msg);
    ConfigInfoLog("Write file:\n %s\n", body_msg.c_str());
    return RET_OK;
}

int32_t DeviceConfig::start_ai()
{
    ai_state_ = 1;
    update_ai_state_to_json_file();
    return RET_OK;
}

int32_t DeviceConfig::stop_ai()
{
    ai_state_ = 0;
    update_ai_state_to_json_file();
    return RET_OK;
}

int32_t DeviceConfig::get_ai_state(uint8_t *enable)
{
    *enable = ai_state_;
    return RET_OK;
}

int32_t DeviceConfig::update_ai_state_to_json_file()
{
    if(confirm_file_name(files_root_path_.data(), config_file_name_.data()) < 0)
    {
        std::string touch = "touch "+config_file_path_;
        __SYSTEM_CALL__(touch.data());
    }
    Json::Value  json_root_node;
    if(DeviceConfigPublic::open_json_file(config_file_path_, json_root_node) != RET_OK)
    {
        // return RET_ERROR;
    }
    if (ai_state_)
    {
        json_root_node["AINN"]["Enable"] = 1;
    }
    else
    {
        json_root_node["AINN"]["Enable"] = 0;
    }    
    Json::String body_msg;
    DeviceConfigPublic::write_json_file(config_file_path_, json_root_node, body_msg);
    ConfigInfoLog("Write file:\n %s\n", body_msg.c_str());
    return RET_OK;
}
