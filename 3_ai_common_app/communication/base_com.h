#pragma once

#include <pthread.h>
#include <linux/types.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <net/if.h>
#include <netinet/tcp.h>

#include <functional>
#include <vector>
#include <map>

#define COMM_BUFFER_SIZE                   (2*1024*1024)

class ComBuffer
{
public:
    ComBuffer()
    {
        p_buffer.resize(COMM_BUFFER_SIZE);
    }
    ~ComBuffer()
    {
        //
    }
    std::vector<uint8_t>  p_buffer;
    uint32_t len;

};

using CommDataCallbackFunc = std::function<int32_t(uint8_t *p_data, uint32_t data_len)>;
class BaseCom
{
public:
    virtual ~BaseCom() {};
    virtual int32_t initialize(CommDataCallbackFunc func) = 0;
    virtual int32_t is_connected() = 0;
    virtual int32_t write(uint8_t *p_data, uint32_t data_len, bool directly = false) = 0;
    virtual int32_t read(uint8_t *p_data, uint32_t *p_data_len, uint32_t timeout_ms = 100) = 0;
};
