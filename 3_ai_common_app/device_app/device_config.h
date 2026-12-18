#pragma once

#include <vector>
#include <map>

#include "json/json.h"
#include "algo_wrapper.h"

enum DataEnableFlag
{
    DATA_IS_DISABLED = 0,
    DATA_IS_ENABLED = 1,
    DATA_IS_NOT_SUPPORTED = 2,
    DATA_ENABLE_FLAG_MAX,
};

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
///@defgroup safe getting value from json object
///@{

/**
 * @brief Get the safe json float object
 *
 * @param jsonv
 * @param key
 * @param defaut_val
 * @param key_exist_p true if specific key value exist, otherwise false
 * @return float
 */
inline float get_safe_json_float(Json::Value &jsonv, const char *key, float defaut_val=0, bool *key_exist_p=NULL)
{
    if(key_exist_p)
    {
        *key_exist_p = true;
    }
    if(!jsonv.isMember(key))
    {
        if(key_exist_p)
        {
            *key_exist_p = false;
        }
        return defaut_val;
    }
    Json::ValueType key_type = jsonv[key].type();
    if( (key_type<= Json::booleanValue) && (key_type != Json::stringValue) )
    {
        return (jsonv[key].asFloat());
    }
    if(jsonv[key].isString())
    {
        std::string string_form_value = jsonv[key].asString();
        return (atof(string_form_value.c_str()));
    }

    if(key_exist_p)
    {
        *key_exist_p = false;
    }
    return defaut_val;
}

/**
 * @brief Get the safe json int32_t array object
 *
 * @param jsonv [in] json object
 * @param key [in] key
 * @param array_value [out] specific key array value
 * @param key_exist_p [out] key exist flag to caller
 */
inline void get_safe_json_int_array(Json::Value &jsonv, const char *key, std::vector<int> &array_value, bool *key_exist_p=NULL)
{
    array_value.clear();
    if(key_exist_p)
    {
        *key_exist_p = true;
    }
    if(!jsonv.isMember(key))
    {
        if(key_exist_p)
        {
            *key_exist_p = false;
        }
        return;
    }
    Json::ValueType key_type = jsonv[key].type();
    if(key_type != Json::arrayValue)
    {
        if(key_exist_p)
        {
            *key_exist_p = false;
        }
        return;
    }
    int32_t key_size = jsonv[key].size();
    for(int32_t i=0; i<key_size; i++)
    {
        int32_t node_value = 0;
        auto node = jsonv[key][i];
        auto node_key_type = node.type();
        if( (node_key_type <= Json::booleanValue) && (node_key_type != Json::stringValue) )
        {
            node_value = node.asInt();
        }
        if (node.isString())
        {
            std::string string_form_value = node.asString();
            node_value = atoi(string_form_value.c_str());
        }
        array_value.push_back(node_value);
    }

    if(key_exist_p)
    {
        *key_exist_p = false;
    }
    return;
}

/**
 * @brief Get the safe json int32_t object
 *
 * @param jsonv [in] json object
 * @param key [in] key value
 * @param defaut_val [in] default value
 * @param key_exist_p [out] true if specific key value exist, otherwise false
 * @return int32_t
 */
inline int32_t get_safe_json_int(Json::Value &jsonv, const char *key, int32_t defaut_val=0, bool *key_exist_p=NULL)
{
    if(key_exist_p)
    {
        *key_exist_p = true;
    }
    if(!jsonv.isMember(key))
    {
        if(key_exist_p)
        {
            *key_exist_p = false;
        }
        return defaut_val;
    }
    Json::ValueType key_type = jsonv[key].type();
    if( (key_type <= Json::booleanValue) && (key_type != Json::stringValue) )
    {
        return (jsonv[key].asInt());
    }
    if (jsonv[key].isString())
    {
        std::string string_form_value = jsonv[key].asString();
        return (atoi(string_form_value.c_str()));
    }
    if(key_exist_p)
    {
        *key_exist_p = false;
    }
    return defaut_val;
}

/**
 * @brief Get the safe json string object
 *
 * @param jsonv [in] json object
 * @param key [in] key value
 * @param defaut_val [in] default value
 * @param key_exist_p true if specific key value exist, otherwise false
 * @return std::string
 */
inline std::string get_safe_json_string(Json::Value &jsonv, const char *key, std::string defaut_val="", bool *key_exist_p=NULL)
{
    if(key_exist_p)
    {
        *key_exist_p = true;
    }
    if(!jsonv.isMember(key))
    {
        if(key_exist_p)
        {
            *key_exist_p = false;
        }
        return defaut_val;
    }
    Json::ValueType key_type = jsonv[key].type();
    if(key_type <= Json::booleanValue)
    {
        return (jsonv[key].asString());
    }
    if(key_exist_p)
    {
        *key_exist_p = false;
    }
    return defaut_val;
}

///@}
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
namespace DeviceConfigPublic
{ 
    int32_t json_config_open(std::string json_file_path);
    int32_t json_config_read_data(std::string json_file_path);
    int32_t json_config_check_file_format(std::string json_file_path);
    int32_t json_config_check_file_integrity(std::string json_file_path);
    int32_t json_config_check_file_validity(std::string json_file_path);
}


class DeviceConfig {
public:
    DeviceConfig();
    ~DeviceConfig();
    
    std::string get_root_path(void);
    std::string get_config_file_name(void);
    
    int32_t set_ai_spec_data_enabled_state(uint8_t spec_data, uint8_t state);
    int32_t get_ai_spec_data_enabled_state(uint8_t spec_data, uint8_t &state);
    bool is_ai_spec_data_enabled_state_on(uint8_t spec_data);

    int32_t update_ai_spec_data_to_json_file();
    
    int32_t get_ai_work_mode(AlgoWorkMode *mode);
    int32_t set_ai_work_mode(AlgoWorkMode mode);
    int32_t update_ai_work_mode_data_to_json_file();

    int32_t start_ai();
    int32_t stop_ai();
    int32_t get_ai_state(uint8_t *enable);
    int32_t update_ai_state_to_json_file();

private:
    Json::Value config_root_json_;
    std::string files_root_path_;
    std::string config_file_name_;
    std::string config_file_path_;

    std::shared_ptr<std::vector<AlgoInputFrameType>> p_input_data_list_ = NULL;
    std::map<AlgoInputFrameType, bool>  input_data_enable_map_;
    AlgoWorkMode active_mode_ = ALGO_CONTINUOUS_RUN_MODE;
    uint8_t ai_state_ = 0;

private:
    int32_t read_config_file(void);
    int32_t parse_all_config(void);
    void parse_supported_image(void);
    void parse_ai_woke_mode(void);
    void parse_ai_state(void);
};

