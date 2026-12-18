#pragma once

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdarg.h>
#include <libgen.h>
#include <stdint.h>
#include <syslog.h>

#define LFATAL                      "[F]: "
#define LERROR                      "[E]: "
#define LWARNING                    "[W]: "
#define LINFO                       "[I]: "
#define LDEBUG                      "[D]: "

typedef enum 
{
    MYLOG_LEVEL_DEBUG  = LOG_DEBUG, 
    MYLOG_LEVEL_INFO   = LOG_INFO ,
    MYLOG_LEVEL_WARNING = LOG_WARNING ,
    MYLOG_LEVEL_ERROR  = LOG_ERR ,
    MYLOG_LEVEL_FATAL  = LOG_CRIT ,
} MyLogLevel;

typedef enum 
{
    DEPTH_CAPTURE_TO_SOCKET_DEBUG_SWITCH_BIT = 0,
} ModuleLogBitEnum;


class CameraLog
{
public:
    CameraLog();
    static CameraLog *instance()
    {
        static CameraLog camera_log;
        return &camera_log;
    }

    bool if_log_should_output(ModuleLogBitEnum bit);

    void set_log_level(int32_t level);
    //If the function is defined as class member function, the __attribute__ of format limited parameters counting should includes "this"
    void print_log(MyLogLevel level, int32_t print_direct_flag, const char *module_name, const char *format, ...) __attribute__((format(printf, 5, 6)));
    void dump_hex_buff(const void *ptr, int32_t buflen, const char*module_name, const char *format, ...);
private:
    int32_t use_syslog_;
    int32_t simult_out_terminal_log_;
    int32_t cmd_log_level_;
    
    uint64_t module_log_switch_ = 0x00;
};

#define device_print_log(level, print_direct_flag, module_name, format, ...) CameraLog::instance()->print_log(level, print_direct_flag, module_name, format, ## __VA_ARGS__);
#define set_camera_log_level(level)                                          CameraLog::instance()->set_log_level(level);
#define dump_hex(ptr, buflen, module_name, format, ...)                 CameraLog::instance()->dump_hex_buff(ptr, buflen, module_name, format, ## __VA_ARGS__);
#define if_log_enabled(bit)                                                  CameraLog::instance()->if_log_should_output(bit)


#include <stdint.h>
#include <sys/time.h>
#include <sys/syscall.h>
#include <unistd.h>
class DeviceTime 
{
public:
    static uint64_t ms_timestamp(void) 
    {
        uint64_t sec = 0, usec = 0;
        struct timeval tv;
        uint64_t val;

        gettimeofday(&tv, NULL);
        sec = tv.tv_sec;
        usec = tv.tv_usec;
        val = sec * 1000;
        val = val + usec / 1000;
        return val;
    }
    static uint64_t ms_timestamp_mono(void)
    {
        struct timespec cur_timespec;
        clock_gettime(CLOCK_MONOTONIC, &cur_timespec);
        return (uint64_t)cur_timespec.tv_sec*1000 + cur_timespec.tv_nsec/1000000;
    }

    static uint64_t us_timestamp_mono(void)
    {
        struct timespec cur_timespec;
        clock_gettime(CLOCK_MONOTONIC, &cur_timespec);
        return (uint64_t)cur_timespec.tv_sec*1000000 + cur_timespec.tv_nsec/1000;
    }
    
    static void gettimeofday_mono(struct timeval *p_time_val)
    {
        struct timespec cur_timespec;
        clock_gettime(CLOCK_MONOTONIC, &cur_timespec);
        p_time_val->tv_sec  = cur_timespec.tv_sec;
        p_time_val->tv_usec = cur_timespec.tv_nsec/1000;//us
    }

    static void gettimeofday_local(struct timeval *p_time_val)
    {
        gettimeofday(p_time_val, NULL);
    }

    static uint64_t timeval_2_timestamp(struct timeval &val)
    {
        return (uint64_t)val.tv_sec*1000 + val.tv_usec/1000;
    }
};
#define __THREAD__ID__	    syscall(__NR_gettid)
#define __MY_LOCAL_TIMESTAMP__	DeviceTime::ms_timestamp()
#define __MY_MONO_TIMESTAMP__	DeviceTime::ms_timestamp_mono()
#define __MY_MONO_TIMESTAMP_US__	DeviceTime::us_timestamp_mono()
#define __MY_MONO_TIMEVAL__(val)	DeviceTime::gettimeofday_mono(val)
#define __MY_LOCAL_TIMEVAL__(val)	DeviceTime::gettimeofday_local(val)
#define __MY_TIMEVAL_2_TIMESTAMP__(val)	DeviceTime::timeval_2_timestamp(val)
