#pragma once
#include <sys/time.h>
#include "log_engine.h"

#define DEVICE_LOG_NAME                     "Main"
#define TOF_MODULE_LOG_NAME                 "ToF"
#define RGB_MODULE_LOG_NAME                 "RGB"
#define ALG_MODULE_LOG_NAME                 "Algo"
#define RK_ISP_LOG_NAME                     "RKISP"
#define PROTOCOL_MODULE_LOG_NAME            "Proto"
#define PERIPH_TEST_MODULE_LOG_NAME         "PeriphT"
#define UPGRADE_MODULE_LOG_NAME             "Upgrade"
#define CONFIG_MODULE_LOG_NAME              "Config"
#define PERIPHERAL_MODULE_LOG_NAME          "Periph"
#define MCU_MODULE_LOG_NAME                 "MCU"
#define BRIDGE_MODULE_LOG_NAME              "Bridge"
#define SOCK_COM_MODULE_LOG_NAME            "SockCom"
#define MISC_MODULE_LOG_NAME                "Misc"

#define DeviceFatalLog(format, ...)        do{device_print_log(MYLOG_LEVEL_FATAL,   0, DEVICE_LOG_NAME, "[%10lu,%16lu] " LFATAL "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__ , __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define DeviceErrorLog(format, ...)        do{device_print_log(MYLOG_LEVEL_ERROR,   0, DEVICE_LOG_NAME, "[%10lu,%16lu] " LERROR "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define DeviceWarnLog(format, ...)         do{device_print_log(MYLOG_LEVEL_WARNING, 0, DEVICE_LOG_NAME, "[%10lu,%16lu] " LWARNING "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define DeviceInfoLog(format, ...)         do{device_print_log(MYLOG_LEVEL_INFO,    0, DEVICE_LOG_NAME, "[%10lu,%16lu] " LINFO "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define DeviceDebugLog(format, ...)        do{device_print_log(MYLOG_LEVEL_DEBUG,   0, DEVICE_LOG_NAME, "[%10lu,%16lu] " LDEBUG "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)

#define DeviceHereLog()                    do{DeviceInfoLog("Get here\n");}while(0)
#define DeviceErrorHereLog()               do{DeviceErrorLog("Get error here\n");}while(0)

#define CamFatalLog(format, ...)        do{device_print_log(MYLOG_LEVEL_FATAL,   0, TOF_MODULE_LOG_NAME, "[%10lu,%16lu] " LFATAL "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__ , __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define CamErrorLog(format, ...)        do{device_print_log(MYLOG_LEVEL_ERROR,   0, TOF_MODULE_LOG_NAME, "[%10lu,%16lu] " LERROR "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define CamWarnLog(format, ...)         do{device_print_log(MYLOG_LEVEL_WARNING, 0, TOF_MODULE_LOG_NAME, "[%10lu,%16lu] " LWARNING "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define CamInfoLog(format, ...)         do{device_print_log(MYLOG_LEVEL_INFO,    0, TOF_MODULE_LOG_NAME, "[%10lu,%16lu] " LINFO "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define CamBaseLog(format, ...)         do{device_print_log(MYLOG_LEVEL_DEBUG,   0, TOF_MODULE_LOG_NAME, "[%10lu,%16lu] " LDEBUG "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)


#define RkIspFatalLog(format, ...)         do{device_print_log(MYLOG_LEVEL_FATAL,   0, RK_ISP_LOG_NAME, "[%10lu,%16lu] " LFATAL "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__ , __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define RkIspErrorLog(format, ...)         do{device_print_log(MYLOG_LEVEL_ERROR,   0, RK_ISP_LOG_NAME, "[%10lu,%16lu] " LERROR "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define RkIspWarnLog(format, ...)          do{device_print_log(MYLOG_LEVEL_WARNING, 0, RK_ISP_LOG_NAME, "[%10lu,%16lu] " LWARNING "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define RkIspInfoLog(format, ...)          do{device_print_log(MYLOG_LEVEL_INFO,    0, RK_ISP_LOG_NAME, "[%10lu,%16lu] " LINFO "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define RkIspBaseLog(format, ...)          do{device_print_log(MYLOG_LEVEL_DEBUG,   0, RK_ISP_LOG_NAME, "[%10lu,%16lu] " LDEBUG "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)


#define RgbCamFatalLog(format, ...)        do{device_print_log(MYLOG_LEVEL_FATAL,   0, RGB_MODULE_LOG_NAME, "[%10lu,%16lu] " LFATAL "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__ , __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define RgbCamErrorLog(format, ...)        do{device_print_log(MYLOG_LEVEL_ERROR,   0, RGB_MODULE_LOG_NAME, "[%10lu,%16lu] " LERROR "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define RgbCamWarnLog(format, ...)         do{device_print_log(MYLOG_LEVEL_WARNING, 0, RGB_MODULE_LOG_NAME, "[%10lu,%16lu] " LWARNING "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define RgbCamInfoLog(format, ...)         do{device_print_log(MYLOG_LEVEL_INFO,    0, RGB_MODULE_LOG_NAME, "[%10lu,%16lu] " LINFO "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define RgbCamBaseLog(format, ...)         do{device_print_log(MYLOG_LEVEL_DEBUG,   0, RGB_MODULE_LOG_NAME, "[%10lu,%16lu] " LDEBUG "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)

#define AlgoFatalLog(format, ...)          do{device_print_log(MYLOG_LEVEL_FATAL,   0, ALG_MODULE_LOG_NAME, "[%10lu,%16lu] " LFATAL "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__ , __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define AlgoErrorLog(format, ...)          do{device_print_log(MYLOG_LEVEL_ERROR,   0, ALG_MODULE_LOG_NAME, "[%10lu,%16lu] " LERROR "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define AlgoWarnLog(format, ...)           do{device_print_log(MYLOG_LEVEL_WARNING, 0, ALG_MODULE_LOG_NAME, "[%10lu,%16lu] " LWARNING "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define AlgoInfoLog(format, ...)           do{device_print_log(MYLOG_LEVEL_INFO,    0, ALG_MODULE_LOG_NAME, "[%10lu,%16lu] " LINFO "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define AlgoDebugLog(format, ...)          do{device_print_log(MYLOG_LEVEL_DEBUG,   0, ALG_MODULE_LOG_NAME, "[%10lu,%16lu] " LDEBUG "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)

#define ProtoFatalLog(format, ...)         do{device_print_log(MYLOG_LEVEL_FATAL,   0, PROTOCOL_MODULE_LOG_NAME, "[%10lu,%16lu] " LFATAL "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__ , __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define ProtoErrorLog(format, ...)         do{device_print_log(MYLOG_LEVEL_ERROR,   0, PROTOCOL_MODULE_LOG_NAME, "[%10lu,%16lu] " LERROR "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define ProtoWarnLog(format, ...)          do{device_print_log(MYLOG_LEVEL_WARNING, 0, PROTOCOL_MODULE_LOG_NAME, "[%10lu,%16lu] " LWARNING "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define ProtoInfoLog(format, ...)          do{device_print_log(MYLOG_LEVEL_INFO,    0, PROTOCOL_MODULE_LOG_NAME, "[%10lu,%16lu] " LINFO "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define ProtoDebugLog(format, ...)         do{device_print_log(MYLOG_LEVEL_DEBUG,   0, PROTOCOL_MODULE_LOG_NAME, "[%10lu,%16lu] " LDEBUG "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)

#define PeriphTestFatalLog(format, ...)    do{device_print_log(MYLOG_LEVEL_FATAL,   0, PERIPH_TEST_MODULE_LOG_NAME, "[%10lu,%16lu] " LFATAL "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__ , __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define PeriphTestErrorLog(format, ...)    do{device_print_log(MYLOG_LEVEL_ERROR,   0, PERIPH_TEST_MODULE_LOG_NAME, "[%10lu,%16lu] " LERROR "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define PeriphTestWarnLog(format, ...)     do{device_print_log(MYLOG_LEVEL_WARNING, 0, PERIPH_TEST_MODULE_LOG_NAME, "[%10lu,%16lu] " LWARNING "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define PeriphTestInfoLog(format, ...)     do{device_print_log(MYLOG_LEVEL_INFO,    0, PERIPH_TEST_MODULE_LOG_NAME, "[%10lu,%16lu] " LINFO "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define PeriphTestDebugLog(format, ...)    do{device_print_log(MYLOG_LEVEL_DEBUG,   0, PERIPH_TEST_MODULE_LOG_NAME, "[%10lu,%16lu] " LDEBUG "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)

#define UpgradeFatalLog(format, ...)       do{device_print_log(MYLOG_LEVEL_FATAL,   0, UPGRADE_MODULE_LOG_NAME, "[%10lu,%16lu] " LFATAL "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__ , __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define UpgradeErrorLog(format, ...)       do{device_print_log(MYLOG_LEVEL_ERROR,   0, UPGRADE_MODULE_LOG_NAME, "[%10lu,%16lu] " LERROR "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define UpgradeWarnLog(format, ...)        do{device_print_log(MYLOG_LEVEL_WARNING, 0, UPGRADE_MODULE_LOG_NAME, "[%10lu,%16lu] " LWARNING "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define UpgradeInfoLog(format, ...)        do{device_print_log(MYLOG_LEVEL_INFO,    0, UPGRADE_MODULE_LOG_NAME, "[%10lu,%16lu] " LINFO "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define UpgradeDebugLog(format, ...)       do{device_print_log(MYLOG_LEVEL_DEBUG,   0, UPGRADE_MODULE_LOG_NAME, "[%10lu,%16lu] " LDEBUG "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)

#define ConfigFatalLog(format, ...)        do{device_print_log(MYLOG_LEVEL_FATAL,   0, CONFIG_MODULE_LOG_NAME, "[%10lu,%16lu] " LFATAL "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__ , __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define ConfigErrorLog(format, ...)        do{device_print_log(MYLOG_LEVEL_ERROR,   0, CONFIG_MODULE_LOG_NAME, "[%10lu,%16lu] " LERROR "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define ConfigWarnLog(format, ...)         do{device_print_log(MYLOG_LEVEL_WARNING, 0, CONFIG_MODULE_LOG_NAME, "[%10lu,%16lu] " LWARNING "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define ConfigInfoLog(format, ...)         do{device_print_log(MYLOG_LEVEL_INFO,    0, CONFIG_MODULE_LOG_NAME, "[%10lu,%16lu] " LINFO "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define ConfigDebugLog(format, ...)        do{device_print_log(MYLOG_LEVEL_DEBUG,   0, CONFIG_MODULE_LOG_NAME, "[%10lu,%16lu] " LDEBUG "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)

#define PeriphFatalLog(format, ...)        do{device_print_log(MYLOG_LEVEL_FATAL,   0, PERIPHERAL_MODULE_LOG_NAME, "[%10lu,%16lu] " LFATAL "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__ , __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define PeriphErrorLog(format, ...)        do{device_print_log(MYLOG_LEVEL_ERROR,   0, PERIPHERAL_MODULE_LOG_NAME, "[%10lu,%16lu] " LERROR "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define PeriphWarnLog(format, ...)         do{device_print_log(MYLOG_LEVEL_WARNING, 0, PERIPHERAL_MODULE_LOG_NAME, "[%10lu,%16lu] " LWARNING "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define PeriphInfoLog(format, ...)         do{device_print_log(MYLOG_LEVEL_INFO,    0, PERIPHERAL_MODULE_LOG_NAME, "[%10lu,%16lu] " LINFO "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define PeriphDebugLog(format, ...)        do{device_print_log(MYLOG_LEVEL_DEBUG,   0, PERIPHERAL_MODULE_LOG_NAME, "[%10lu,%16lu] " LDEBUG "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)

#define McuFatalLog(format, ...)           do{device_print_log(MYLOG_LEVEL_FATAL,   0, MCU_MODULE_LOG_NAME, "[%10lu,%16lu] " LFATAL "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__ , __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define McuErrorLog(format, ...)           do{device_print_log(MYLOG_LEVEL_ERROR,   0, MCU_MODULE_LOG_NAME, "[%10lu,%16lu] " LERROR "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define McuWarnLog(format, ...)            do{device_print_log(MYLOG_LEVEL_WARNING, 0, MCU_MODULE_LOG_NAME, "[%10lu,%16lu] " LWARNING "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define McuInfoLog(format, ...)            do{device_print_log(MYLOG_LEVEL_INFO,    0, MCU_MODULE_LOG_NAME, "[%10lu,%16lu] " LINFO "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define McuDebugLog(format, ...)           do{device_print_log(MYLOG_LEVEL_DEBUG,   0, MCU_MODULE_LOG_NAME, "[%10lu,%16lu] " LDEBUG "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)

#define BridgeFatalLog(format, ...)        do{device_print_log(MYLOG_LEVEL_FATAL,   0, BRIDGE_MODULE_LOG_NAME, "[%10lu,%16lu] " LFATAL "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__ , __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define BridgeErrorLog(format, ...)        do{device_print_log(MYLOG_LEVEL_ERROR,   0, BRIDGE_MODULE_LOG_NAME, "[%10lu,%16lu] " LERROR "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define BridgeWarnLog(format, ...)         do{device_print_log(MYLOG_LEVEL_WARNING, 0, BRIDGE_MODULE_LOG_NAME, "[%10lu,%16lu] " LWARNING "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define BridgeInfoLog(format, ...)         do{device_print_log(MYLOG_LEVEL_INFO,    0, BRIDGE_MODULE_LOG_NAME, "[%10lu,%16lu] " LINFO "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define BridgeDebugLog(format, ...)        do{device_print_log(MYLOG_LEVEL_DEBUG,   0, BRIDGE_MODULE_LOG_NAME, "[%10lu,%16lu] " LDEBUG "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)

#define SockComFatalLog(format, ...)       do{device_print_log(MYLOG_LEVEL_FATAL,   0, SOCK_COM_MODULE_LOG_NAME, "[%10lu,%16lu] " LFATAL "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__ , __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define SockComErrorLog(format, ...)       do{device_print_log(MYLOG_LEVEL_ERROR,   0, SOCK_COM_MODULE_LOG_NAME, "[%10lu,%16lu] " LERROR "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define SockComWarnLog(format, ...)        do{device_print_log(MYLOG_LEVEL_WARNING, 0, SOCK_COM_MODULE_LOG_NAME, "[%10lu,%16lu] " LWARNING "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define SockComInfoLog(format, ...)        do{device_print_log(MYLOG_LEVEL_INFO,    0, SOCK_COM_MODULE_LOG_NAME, "[%10lu,%16lu] " LINFO "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)
#define SockComDebugLog(format, ...)       do{device_print_log(MYLOG_LEVEL_DEBUG,   0, SOCK_COM_MODULE_LOG_NAME, "[%10lu,%16lu] " LDEBUG "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);}while(0)


#define DeviceHexDump(ptr, buflen, format, ...)  dump_hex(ptr, buflen, MISC_MODULE_LOG_NAME, "[%10lu,%16lu] " LDEBUG "[%s,%04d] " format, __MY_MONO_TIMESTAMP__, __MY_LOCAL_TIMESTAMP__, __func__, __LINE__, ##__VA_ARGS__);

#define CAM_ELAPSED_TIME_DEBUG              0

#if CAM_ELAPSED_TIME_DEBUG
#define DEVICE_ENTER_FUNCTION(magic) \
    { \
        auto steady_clock_start_ ## magic = chrono::steady_clock::now(); \

#define DEVICE_EXIT_FUNCTION(magic, print) \
        auto steady_clock_end_ ## magic = chrono::steady_clock::now(); \
        if(print) DeviceInfoLog("TestDelay: Magic:<%s>, cur time:%lu, start:%lu elapsed time in ms: %lu", # magic, \
        chrono::time_point_cast<chrono::microseconds>(steady_clock_end_ ## magic).time_since_epoch().count() / 1000, \
        chrono::time_point_cast<chrono::microseconds>(steady_clock_start_ ## magic).time_since_epoch().count() / 1000, \
        chrono::duration_cast<chrono::microseconds>(steady_clock_end_ ## magic - steady_clock_start_ ## magic).count() / 1000); \
    }
#else

#define DEVICE_ENTER_FUNCTION(magic)
#define DEVICE_EXIT_FUNCTION(magic, print)

#endif

#define CAM_ELAPSE_FUNCTION_WRAPPER(magic, print, proc_body) \
    { \
        auto steady_clock_start_ ## magic = chrono::steady_clock::now();\
        { \
            proc_body \
        } \
        auto steady_clock_end_ ## magic = chrono::steady_clock::now(); \
        if(print) \
        { \
            DeviceInfoLog("TestDelay: Magic:<%s>, cur time:%lu elapsed time in ms: %lu", # magic,\
                chrono::time_point_cast<chrono::microseconds>(steady_clock_end_ ## magic).time_since_epoch().count() / 1000, \
                chrono::duration_cast<chrono::microseconds>(steady_clock_end_ ## magic - steady_clock_start_ ## magic).count() / 1000); \
        }\
    }
