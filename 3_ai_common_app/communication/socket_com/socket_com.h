#pragma once
#include <pthread.h>
#include <linux/types.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <net/if.h>
#include <netinet/tcp.h>

#include <memory>
#include <vector>
#include <string>
#include <future>
#include <deque>
#include <mutex>

#include "base_com.h"
#include "queue/ring_queue.h"

//socket errno
#define SOCKET_OP_RETRY_COUNT                     (5)
#define SOCKET_CMD_PIPE_SERVER_PORT               (9018)
#define SOCKET_OUTDATA_PIPE_SERVER_PORT           (9019)


enum OperateSocketRetunsEnum
{
    OPERATE_SOCKET_TIMEOUT   = -1,
    OPERATE_SOCKET_ERROR     = -2,
    OPERATE_SOCKET_TRY_AGAIN = -3,
};

struct TCPClientInfo
{
    int32_t client_fd = -1;
    struct sockaddr_in client_addr;
};

class SocketTcpCom: public BaseCom
{
public:
    SocketTcpCom(int32_t server_port);
    virtual ~SocketTcpCom();
    virtual int32_t initialize(CommDataCallbackFunc func);
    virtual int32_t is_connected();
    virtual int32_t write(uint8_t *p_data, uint32_t data_len, bool directly = false);
    virtual int32_t read(uint8_t *p_data, uint32_t *p_data_len, uint32_t timeout_ms = 100);
private:
    int32_t open_server(void);
    int32_t close_server(void);

    int32_t check_if_client_connected(fd_set read_fds);
    int32_t check_if_client_data_receive(fd_set read_fds);
    int32_t check_if_client_data_send(fd_set read_fds);

    int32_t close_client(TCPClientInfo *p_client);
    int32_t accept_client(TCPClientInfo *p_client);

    int32_t write_frament_data(uint8_t *p_buffer, uint32_t len);
    int32_t write_data(uint8_t *p_buffer, int32_t len);

    void process_data_thread(void);
    
private:
    uint8_t is_connected_ = false;
    int32_t server_fd_;
    int32_t server_port_;
    TCPClientInfo client_info_;
    CommDataCallbackFunc p_data_recv_func_;
    
    std::mutex fd_lock_;
    
    std::mutex receive_lock_;
    std::condition_variable receive_cond_;
    RingQueue<ComBuffer> *p_recv_queue_;

    std::mutex send_lock_;
    std::condition_variable send_cond_;
    RingQueue<ComBuffer> *p_send_queue_;

    std::thread data_thread_handle_;

};
