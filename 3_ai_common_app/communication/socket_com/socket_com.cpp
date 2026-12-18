#include <iostream>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>
#include <sys/ioctl.h>
#include <sys/prctl.h>
#include <sys/time.h>
#include <errno.h>
#include <stdint.h>
#include <stdbool.h>
#include <linux/types.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <net/if.h>
#include <netinet/tcp.h>
#include <fcntl.h>
#include <thread>
#include <assert.h>
#include <pthread.h>


#include "socket_com.h"
#include "log/device_log.h"
#include "misc/misc_func.h"


SocketTcpCom::SocketTcpCom(int32_t server_port)
{
    server_port_ = server_port;
    p_recv_queue_ = new RingQueue<ComBuffer>(2);
    p_send_queue_ = new RingQueue<ComBuffer>(2);
}

SocketTcpCom::~SocketTcpCom()
{
    delete p_recv_queue_;
    delete p_send_queue_;
}

int32_t SocketTcpCom::open_server()
{
    int32_t option = 1;
    socklen_t len;
    struct sockaddr_in serv_addr;

    server_fd_ = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (server_fd_ < 0)
    {
        SockComInfoLog("Create a TCP server failed, error:%s\n", strerror(errno));
        return RET_ERROR;
    }

    int32_t on = 1;
    len = sizeof(option);
    if (-1 == setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, (void *)&option, len))
    {
        SockComInfoLog("Call setsockopt<%s> failed, errno:%s\n", "SO_REUSEADDR", strerror(errno));
        return RET_ERROR;
    }

    if (-1 == setsockopt(server_fd_, IPPROTO_TCP, TCP_NODELAY, (void *)&on, sizeof(on)))
    {
        SockComInfoLog("Call setsockopt<%s> failed, errno:%s\n", "TCP_NODELAY", strerror(errno));
        return RET_ERROR;
    }

    option = 512;
    len = sizeof(option);
    if (-1 == setsockopt(server_fd_, IPPROTO_TCP, TCP_MAXSEG, (void *)&option, len))
    {
        SockComInfoLog("Call setsockopt<%s> failed, errno:%s\n", "TCP_MAXSEG", strerror(errno));
        return RET_ERROR;
    }
    int32_t optval = 0;

    optval = 0;
    len = sizeof(optval);
    getsockopt(server_fd_, IPPROTO_TCP, TCP_MAXSEG, &optval, &len);
    SockComInfoLog("Get TCP_MAXSEG = %d\n",  optval);

    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    serv_addr.sin_port = htons(server_port_);

    if (bind(server_fd_, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) == -1)
    {
        SockComInfoLog("Bind the server port:%d failed, errno:%s\n", server_port_, strerror(errno));
        return RET_ERROR;
    }
    if (listen(server_fd_, 20) == -1)
    {
        //SockComInfoLog("Listen the server failed, error:%s\n", strerror(errno));
        return RET_ERROR;
    }
    return RET_OK;
}


int32_t SocketTcpCom::close_server()
{
    if(server_fd_ > 0)
    {
        close (server_fd_);
        SockComInfoLog("Close the server\n");
    }
    server_fd_ = -1;
    return RET_OK;
}

int32_t SocketTcpCom::accept_client(TCPClientInfo *p_client)
{
    int32_t client_fd;
    struct sockaddr_in client_addr;

    socklen_t addr_sz = sizeof(client_addr);
    client_fd = accept(server_fd_, (struct sockaddr *)&client_addr, &addr_sz);
    if (client_fd > 0)
    {
        SockComWarnLog("Get a client, fd=%d\n", client_fd);
        int32_t flags = fcntl(client_fd, F_GETFD);
        flags |= FD_CLOEXEC;
        fcntl(client_fd, F_SETFD, flags);
        p_client->client_fd   = client_fd;
        p_client->client_addr = client_addr;
        return RET_OK;
    }
    else
    {
        SockComWarnLog("Get client failed, errno=%d\n", errno);
    }
    return RET_ERROR;
}

int32_t SocketTcpCom::write_frament_data(uint8_t *p_buffer, uint32_t len)
{
    int32_t ret_wr_len;

    ret_wr_len = ::write(client_info_.client_fd, p_buffer, len);
    if(ret_wr_len < 0)
    {
        switch(errno)
        {
            case EINTR:
            case EAGAIN:
            {
                SockComWarnLog("Select failed, errno=%d:%s, try it again\n", errno, strerror(errno));
                return OPERATE_SOCKET_TRY_AGAIN;
            }
            break;
        }
        SockComWarnLog("Write failed, returned length=%d, expected len=%d, errno=%d:%s\n", ret_wr_len, len, errno, strerror(errno));
        return OPERATE_SOCKET_ERROR;
    }
    else if ((uint32_t)ret_wr_len != len)
    {
        SockComWarnLog("Write failed, returned length=%d, expected length=%d\n", ret_wr_len, len);
    }

    return ret_wr_len;
}

int32_t SocketTcpCom::write_data(uint8_t *p_buffer, int32_t len)
{
    int32_t total_write_bytes = 0;
    int32_t write_bytes = 0;
    int32_t write_try_count = 0;

    /*write frame to socket*/
    int32_t total_package_size = len;
    total_write_bytes = 0;
    write_try_count   = 0;
    while (total_write_bytes < total_package_size)
    {
        write_bytes = write_frament_data(p_buffer + total_write_bytes, total_package_size - total_write_bytes);
        if (write_bytes == OPERATE_SOCKET_ERROR)
        {
            SockComInfoLog("Write data bytes failed\n");
            goto CLOSE_SOCKET;
        }
        else if ( (write_bytes == OPERATE_SOCKET_TIMEOUT) || (write_bytes == OPERATE_SOCKET_TRY_AGAIN) )
        {
            SockComInfoLog("Write the data timeout try count=%d\n", write_try_count);
            if((++write_try_count) >= SOCKET_OP_RETRY_COUNT)
            {
                SockComInfoLog("Write the data timeout error\n");
                goto CLOSE_SOCKET;
            }
            my_msleep(10);
            continue;
        }
        write_try_count = 0;
        total_write_bytes += write_bytes;
    }

    return RET_OK;

CLOSE_SOCKET:
    close_client(&client_info_);
    return RET_ERROR;
}

int32_t SocketTcpCom::close_client(TCPClientInfo *p_client)
{
    if(p_client->client_fd > 0)
    {
        close(p_client->client_fd);
        SockComInfoLog("Close the client fd=%d\n", p_client->client_fd);
    }
    p_client->client_fd = -1;
    return RET_OK;
}

int32_t SocketTcpCom::check_if_client_connected(fd_set read_fds)
{
    if(FD_ISSET(server_fd_, &read_fds)) 
    {
        TCPClientInfo client;
        if(accept_client(&client) == RET_OK)
        {
            close_client(&client_info_);/*Close old one*/
            client_info_ = client;
            return RET_OK;
        }
    }
    return RET_ERROR;
}

int32_t SocketTcpCom::check_if_client_data_receive(fd_set read_fds)
{
    ComBuffer *p_buffer = p_recv_queue_->p_buf_in_[0];

    if(client_info_.client_fd>0 && FD_ISSET(client_info_.client_fd, &read_fds)) 
    {
        int32_t read_len = ::read(client_info_.client_fd, p_buffer->p_buffer.data(), COMM_BUFFER_SIZE);
        if(read_len <= 0)
        {
            switch(errno)
            {
                case EINTR:
                case EAGAIN:
                {
                    SockComWarnLog("Read failed, returned:%d errno=%d:%s, try it again\n", read_len, errno, strerror(errno));
                    return OPERATE_SOCKET_TRY_AGAIN;
                }
                break;
                default:
                close_client(&client_info_);/*Close old one*/
                break;
            }
            SockComErrorLog("Read failed, returned length = %d, errno = %d:%s \n", read_len, errno, strerror(errno));
            return OPERATE_SOCKET_ERROR;
        }
        else
        {
            SockComInfoLog("============================ Read client data length = %d\n", read_len);
            p_buffer->len = read_len;
            if(p_data_recv_func_)
            {
                p_data_recv_func_(p_buffer->p_buffer.data(), p_buffer->len);
            }
            std::unique_lock<std::mutex> lock(receive_lock_);
            p_recv_queue_->push(&p_recv_queue_->p_buf_in_[0]);
            receive_cond_.notify_all();
        }
    }
   
    return RET_OK;
}

int32_t SocketTcpCom::check_if_client_data_send(fd_set read_fds)
{
    while(client_info_.client_fd>0 && p_send_queue_->pop())
    {
        ComBuffer *p_buffer = p_send_queue_->p_buf_out_[0];
        write_data(p_buffer->p_buffer.data(), p_buffer->len);
    }
   
    return RET_OK;
}

int32_t SocketTcpCom::initialize(CommDataCallbackFunc func)
{
    p_data_recv_func_ = func;
    data_thread_handle_ = std::thread(&SocketTcpCom::process_data_thread, this);
    pthread_setname_np(data_thread_handle_.native_handle(), "TcpComm");
    data_thread_handle_.detach();
    return RET_OK;
}

int32_t SocketTcpCom::is_connected()
{
    if(client_info_.client_fd>0)
    {
        is_connected_ = true;
    }
    else
    {
        is_connected_ = false;
    }
    return is_connected_;
}

int32_t SocketTcpCom::write(uint8_t *p_data, uint32_t data_len, bool directly)
{
    if(directly)
    {
        std::unique_lock<std::mutex> fd_lock(fd_lock_);
        if (client_info_.client_fd < 0)
        {
            return RET_ERROR;
        }
        return (write_data(p_data, data_len));
    }
    else
    {
        std::unique_lock<std::mutex> lock(send_lock_);
        ComBuffer *p_com_buf = p_send_queue_->p_buf_in_[0];
        if (p_com_buf->p_buffer.size() < data_len)
        {
            uint32_t realloc_size = data_len+UINT8_MAX;
            SockComInfoLog("Realloc the send buffer size to %u\n", realloc_size);
            p_com_buf->p_buffer.resize(realloc_size);
        }
        memcpy( p_com_buf->p_buffer.data(), p_data, data_len);
        p_com_buf->len = data_len;
        p_send_queue_->push(&p_send_queue_->p_buf_in_[0]);
        send_cond_.notify_all();
    }
    return RET_OK;
}

int32_t SocketTcpCom::read(uint8_t *p_data, uint32_t *p_data_len, uint32_t timeout_ms)
{
    *p_data_len = 0;
    std::unique_lock<std::mutex> lock(receive_lock_);
	if(p_recv_queue_->pop())
	{
        memcpy(p_data, p_recv_queue_->p_buf_out_[0]->p_buffer.data(), p_recv_queue_->p_buf_out_[0]->len);
        *p_data_len = p_recv_queue_->p_buf_out_[0]->len;
	}
	else
	{
        if(receive_cond_.wait_for(lock, std::chrono::milliseconds(timeout_ms)) == std::cv_status::timeout)
        {
            return RET_ERROR;
        }
		if(p_recv_queue_->pop())
        {
            memcpy(p_data, p_recv_queue_->p_buf_out_[0]->p_buffer.data(), p_recv_queue_->p_buf_out_[0]->len);
            *p_data_len = p_recv_queue_->p_buf_out_[0]->len;
        }
        else
        {
            return RET_ERROR;
        }
	}
    return RET_OK;
}

void SocketTcpCom::process_data_thread(void)
{
#ifdef CAM_CPU_AFFINITY
    int32_t cpu_nr = PROCESS_CMD_THREAD_CPU_ID;
    SockComInfoLog("The thread ID = %ld, cpu_nr = %d\n", gettidv1(), cpu_nr);
    set_cpu_affinity(cpu_nr);
#else
    SockComInfoLog("The thread ID = %ld, cpu_nr = scheduler\n", gettidv1());
#endif
    SockComInfoLog("Start the process data thread\n");
    while(1)
    {
        if(open_server() != RET_OK)
        {
            close_server();
            my_sleep(1);
        }

        int32_t max_fd = -1;
        fd_set read_fds;
        struct timeval tv;
        while (1)
        {
            FD_ZERO(&read_fds);
            FD_SET(server_fd_, &read_fds);
            max_fd = server_fd_;

            std::unique_lock<std::mutex> fd_lock(fd_lock_);
            if(client_info_.client_fd > 0)
            {
                FD_SET(client_info_.client_fd, &read_fds);
                max_fd =  std::max(max_fd, client_info_.client_fd);
            }

            tv.tv_sec = 0;
            tv.tv_usec = 10000;//us
            int32_t ret = select(max_fd + 1, &read_fds, NULL, NULL, &tv);
            if(ret < 0) 
            {
                DeviceWarnLog("Select error:%d, break\n", errno);
                close_client(&client_info_);
                my_msleep(10);//sleep 10ms
                continue;
            }
            if(ret > 0)
            {
                if(check_if_client_connected(read_fds) == RET_OK)
                {
                    /*Get a new client, the older clients are invalid*/
                    continue;
                }
                check_if_client_data_receive(read_fds);
            }
            check_if_client_data_send(read_fds);
        }
    }

    DeviceWarnLog("Exit the thread\n");
}
