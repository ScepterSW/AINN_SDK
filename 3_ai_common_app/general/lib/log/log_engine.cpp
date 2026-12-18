#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <syslog.h>
#include <unistd.h>
#include <fcntl.h>

#include <cinttypes>
#include <string>

#include "log/device_log.h"

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//! The following codes are closely associated with core logging
///@{

#define OPEN_STDOUT_SAME_THREAD   0

CameraLog::CameraLog()
{
    int32_t mod_log_fd, tmp_fd;
    std::string file_name;

    file_name = "/root/module_log_switch";
    mod_log_fd = open(file_name.c_str(), O_RDONLY, 0644);
    if (mod_log_fd > 0 ) 
    {
        char tmp_buf[0x40] = {0x00};
        read(mod_log_fd, tmp_buf, sizeof (tmp_buf));
        sscanf(tmp_buf, "%" PRIu64 "", &module_log_switch_);
        close (mod_log_fd);
    }

    use_syslog_ = 1;
    file_name = "/tmp/no_use_syslog";
    tmp_fd = open(file_name.c_str(), O_RDONLY, 0644);
    if (tmp_fd > 0 ) 
    {
        use_syslog_ = 0;
        close(tmp_fd);
        printf("Open file:%s successfully\n", file_name.c_str());
    }
    else
    {
        printf("Open file:%s failed\n", file_name.c_str());
    }
    // use_syslog_ = 0;

    file_name = "/userdata/sot_log";
    simult_out_terminal_log_ = 0;
    tmp_fd = open(file_name.c_str(), O_RDONLY, 0644);
    if (tmp_fd > 0 ) 
    {
        simult_out_terminal_log_ = 1;
        close(tmp_fd);
        printf("Open file:%s successfully\n", file_name.c_str());
    }
    else
    {
        printf("Open file:%s failed\n", file_name.c_str());
    }

    cmd_log_level_ = MYLOG_LEVEL_INFO;
    if(use_syslog_)
    {
        openlog("ai_common_app", LOG_PID | LOG_CONS, LOG_USER);
    }
}

bool CameraLog::if_log_should_output(ModuleLogBitEnum bit)
{
    if(module_log_switch_&(0x01<<bit))
    {
        return true;
    }
    return false;
}

void CameraLog::set_log_level(int32_t level)
{
    if (level <= MYLOG_LEVEL_FATAL)
    {
        level = MYLOG_LEVEL_FATAL;
    }
    if (level >= MYLOG_LEVEL_DEBUG)
    {
        level = MYLOG_LEVEL_DEBUG;
    }
    cmd_log_level_ = level;
}

void CameraLog::print_log(MyLogLevel level, int32_t print_direct_flag, const char*module_name, const char *format, ...) 
{
    if (level > cmd_log_level_)
    {
        return;
    }
    char  *p = NULL;
    va_list args;
    char buf[1024] = { 0 };

    va_start(args, format);
    vsnprintf(buf, sizeof(buf)-1, format, args);
    if(strlen(buf)>0 && (buf[strlen(buf)-1] != '\n'))
    {
        buf[strlen(buf)] = '\n';
    }
    p = buf;
    if(use_syslog_)
    {
        syslog(level, "[%8s],%s", module_name, p);
        if(simult_out_terminal_log_)
        {
            printf("[%8s],%s", module_name, p);
        }
    }
    else
    {
        printf("[%8s],%s", module_name, p);
    }
    va_end(args);
}

#define __is_print(ch) ((unsigned int)((ch) - ' ') < 127u - ' ')
void CameraLog::dump_hex_buff(const void *ptr, int32_t buflen, const char*module_name, const char *format, ...)
{
    uint32_t PRINT_BUF_SIZE = 4096;
    const uint8_t *buf = (const uint8_t *)ptr;
    int32_t i, j;
    char print_buf[PRINT_BUF_SIZE] = { 0 };

    va_list args;
    char tag_buf[1024] = { 0 };
    va_start(args, format);
    vsnprintf(tag_buf, sizeof(tag_buf)-1, format, args);
    
    for (i = 0; i < buflen; i += 16)
    {
        snprintf(print_buf+strlen(print_buf), sizeof(print_buf)-strlen(print_buf), 
                 "%08X: ", i);

        for (j = 0; j < 16; j++)
        {
            if (i + j < buflen)
                snprintf(print_buf+strlen(print_buf), sizeof(print_buf)-strlen(print_buf), 
                         "%02X ", buf[i + j]);
            else
                snprintf(print_buf+strlen(print_buf), sizeof(print_buf)-strlen(print_buf), 
                         "   ");
        }
        snprintf(print_buf+strlen(print_buf), sizeof(print_buf)-strlen(print_buf), 
                 " ");

        for (j = 0; j < 16; j++)
        {
            if (i + j < buflen)
                snprintf(print_buf+strlen(print_buf), sizeof(print_buf)-strlen(print_buf), 
                         "%c", __is_print(buf[i + j]) ? buf[i + j] : '.');
        }
        snprintf(print_buf+strlen(print_buf), sizeof(print_buf)-strlen(print_buf), 
                "\n");
        if((strlen(print_buf) + 128) > PRINT_BUF_SIZE )
        {
            break;
        }
    }

    if(use_syslog_)
    {
        syslog(LOG_INFO, "[%8s],%s,%s", module_name, tag_buf, print_buf);
        if(simult_out_terminal_log_)
        {
            printf("[%8s],%s\n%s", module_name, tag_buf, print_buf);
        }
    }
    else
    {
        printf("[%8s],%s\n%s", module_name, tag_buf, print_buf);
    }
    va_end(args);
}


///@}
