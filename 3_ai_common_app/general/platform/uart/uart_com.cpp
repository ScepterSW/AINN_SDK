
#include <iostream>

#include <stdio.h>
#include <stdlib.h>    
#include <string.h>
#include <unistd.h>    
#include <sys/types.h>  
#include <sys/stat.h>   
#include <fcntl.h>      
#include <termios.h>  
#include <errno.h>

#include <thread>

#include "uart_com.h"
#include "log/device_log.h"

#include "misc/misc_func.h"

Uart485Com::Uart485Com(std::string portname, std::string de_pin_name)
{
    de_pin_name_ = de_pin_name;
    uart_name_   = portname;
}

Uart485Com::~Uart485Com()
{
    close();
}

int32_t Uart485Com::open(int32_t baudrate, uint8_t parity, uint8_t databit, uint8_t stopbit, uint8_t sync_flag)
{
    int32_t open_flag = O_RDWR | O_NOCTTY | O_SYNC | O_CLOEXEC;
    if(!sync_flag)
    {
        open_flag |= O_NONBLOCK;
    }
    serial_fd_ = ::open(uart_name_.c_str(), open_flag);
    if(serial_fd_ < 0)
    {
        DeviceInfoLog("Open %s failed\n", uart_name_.c_str());
        return RET_ERROR;
    }
    if(set_attr(baudrate, parity, databit, stopbit) != RET_OK)
    {
        close();
        return RET_ERROR;
    }
    return RET_OK;
}

bool Uart485Com::is_opened()
{
    if (serial_fd_ > 0)
    {
        return true;
    }
    return false;
}

void Uart485Com::close()
{
    if(serial_fd_ > 0)
    {
        ::close(serial_fd_);
    }
    serial_fd_ = -1;
}

int32_t Uart485Com::set_uart_de_mode(uint8_t mode)
{
    uint8_t work_mode[4] = {0x30, 0x00, 0x32, 0x00};
    work_mode[0] = mode + 0x30;
    int32_t fd = ::open(de_pin_name_.c_str(), O_WRONLY | O_CLOEXEC);
    if(fd > 0)
    {
        ssize_t wr_ret = write(fd, work_mode, sizeof(work_mode));
        if (wr_ret != sizeof(work_mode))
        {
            DeviceWarnLog("Control uart de pin failed, return:%ld, errno:%d\n", wr_ret, errno);
        }
        ::close(fd);
        return RET_OK;
    }
    else
    {
        DeviceWarnLog("Open de pin failed\n");
        return RET_ERROR;
    }
    my_msleep(10);
}

int32_t Uart485Com::set_baudrate(int32_t baudrate)
{
#define SET_UART_BAUDRATE(baud) \
        case baud:\
        cfsetispeed(&options, B ## baud);\
        cfsetospeed(&options, B ## baud);\
        break;

    struct termios options;
    if(tcgetattr(serial_fd_, &options) < 0)
    {
        DeviceWarnLog("Get uart attribution failed, with errno:%d\n", errno);
        return RET_ERROR;
    }

    switch(baudrate)
    {
        SET_UART_BAUDRATE(50);
        SET_UART_BAUDRATE(75);
        SET_UART_BAUDRATE(110);
        SET_UART_BAUDRATE(134);
        SET_UART_BAUDRATE(150);
        SET_UART_BAUDRATE(200);
        SET_UART_BAUDRATE(300);
        SET_UART_BAUDRATE(600);
        SET_UART_BAUDRATE(1200);
        SET_UART_BAUDRATE(1800);
        SET_UART_BAUDRATE(2400);
        SET_UART_BAUDRATE(4800);
        SET_UART_BAUDRATE(9600);
        SET_UART_BAUDRATE(19200);
        SET_UART_BAUDRATE(38400);
        SET_UART_BAUDRATE(57600);
        SET_UART_BAUDRATE(115200);
        SET_UART_BAUDRATE(230400);
        SET_UART_BAUDRATE(460800);
        SET_UART_BAUDRATE(500000);
        SET_UART_BAUDRATE(576000);
        SET_UART_BAUDRATE(921600);
        SET_UART_BAUDRATE(1000000);
        SET_UART_BAUDRATE(1152000);
        SET_UART_BAUDRATE(1500000);
        SET_UART_BAUDRATE(2000000);
        SET_UART_BAUDRATE(2500000);
        SET_UART_BAUDRATE(3000000);
        SET_UART_BAUDRATE(3500000);
        SET_UART_BAUDRATE(4000000);
        default:
            DeviceWarnLog("The input baudrate:%d is unknown, use the default value\n", baudrate);
            return RET_ERROR;
            break;
    }
    if((tcsetattr(serial_fd_, TCSANOW, &options)) != 0) 
    { 
        DeviceWarnLog("Set uart attribution failed, with errno:%d\n", errno);
        return RET_ERROR; 
    } 
    return RET_OK;
}

int32_t Uart485Com::set_attr(int32_t baudrate, uint8_t parity, uint8_t databit, uint8_t stopbit)
{
    if(set_baudrate(baudrate) != RET_OK)
    {
        return RET_ERROR;
    }

    struct termios options;
    if(tcgetattr(serial_fd_, &options) < 0)
    {
        DeviceWarnLog("Get the uart attribution failed\n");
        return RET_ERROR;
    }

    // disable IGNBRK for mismatched speed tests; otherwise receive break
    // as \000 chars
    options.c_iflag &= ~IGNBRK;         // disable break processing
    options.c_lflag = 0;                // no signaling chars, no echo,
                                       // no canonical processing
    options.c_oflag = 0;                // no remapping, no delays
    // Setting read() to return immediately with whatever is available.
    options.c_cc[VMIN]  = 0;    // Return immediately with whatever is available
    options.c_cc[VTIME] = 5;    // Wait indefinitely for data (i.e., no timeout in deciseconds)

    options.c_iflag &= ~(IXON | IXOFF | IXANY); // shut off xon/xoff ctrl

    options.c_cflag |= (CLOCAL | CREAD);// ignore modem controls,
                                        // enable reading
    options.c_cflag &= ~CRTSCTS;

    options.c_iflag &= ~(ICRNL | INLCR); // Disable input flags(CR->LF, LF->CR)
    options.c_oflag &= ~ONLCR;           // Disable output flags(LF->CR LF)

    switch(parity)
    {
        case 0:
            options.c_cflag &= ~PARENB;
            options.c_cflag &= ~INPCK;
            break;
        case 1:
            options.c_cflag |= PARENB;
            options.c_cflag |= PARODD;
            options.c_cflag |= INPCK;
            options.c_cflag |= ISTRIP;
            break;
        case 2:
            options.c_cflag |= PARENB;
            options.c_cflag &= ~PARODD;
            options.c_cflag |= INPCK;
            options.c_cflag |= ISTRIP;
            break;
        default:
            DeviceWarnLog("Get an unknown parity:%d\n", parity);
            return RET_ERROR;
    }

    switch(databit)
    {
        case 5:
            options.c_cflag &= ~CSIZE;
            options.c_cflag |= CS5;
            break;
        case 6:
            options.c_cflag &= ~CSIZE;
            options.c_cflag |= CS6;
            break;
        case 7:
            options.c_cflag &= ~CSIZE;
            options.c_cflag |= CS7;
            break;
        case 8:
            options.c_cflag &= ~CSIZE;
            options.c_cflag |= CS8;
            break;
        default:
            DeviceInfoLog("Get an unknown databit:%d\n", databit);
            return RET_ERROR;
    }

    switch(stopbit)
    {
        case 1:
            options.c_cflag &= ~CSTOPB;
            break;
        case 2:
            options.c_cflag |= CSTOPB;
            break;
        default:
            DeviceInfoLog("Get an unknown stopbit:%d\n", stopbit);
            return RET_ERROR;
    }


    if((tcsetattr(serial_fd_, TCSANOW, &options))!=0) 
    { 
        DeviceWarnLog("Set attributes error, errno:%d\n", errno);
        return RET_ERROR; 
    }

    return RET_OK; 
}

void Uart485Com::ensure_send_output()
{
    // Wait until all output written to the serial port has been transmitted.
    if (tcdrain(serial_fd_) == -1) 
    {
        DeviceWarnLog("Call tcdrain failed, errno:%d\n", errno);
    }
}

int32_t Uart485Com::send(const uint8_t *p_buffer, int32_t len)
{
    set_uart_de_mode(0);
    int32_t send_count = 0;
    DeviceInfoLog("Write fd:%d data length:%d\n", serial_fd_, len);
    if (serial_fd_ > 0)
    {
        size_t length = len;
        ssize_t wr_len;
        while(length > 0)
        {
            if((wr_len = write(serial_fd_, p_buffer, length)) <= 0)
            {
                if(wr_len < 0 && errno == EINTR)
                {
                    wr_len = 0;
                }
                else
                {
                    DeviceWarnLog("Write uart data failed, errno:%d\n", errno);
                    break;
                }
            }
            else
            {
                DeviceInfoLog("The write result is:%ld\n", wr_len);
            }
            length   -= wr_len;
            p_buffer += wr_len;
        }
        send_count = len - length;
    }
    if(send_count > 0)
    {
        ensure_send_output();
    }
    return send_count;
}

int32_t Uart485Com::receive(uint8_t *p_buffer, int32_t max_buffer_len, int32_t min_expect_len, uint32_t timeout_ms)
{
    fd_set read_set;
    struct timeval wait;
    set_uart_de_mode(1); 
    int32_t read_length   = 0;
    uint64_t deadline_time = __MY_MONO_TIMESTAMP__ + timeout_ms;
    while (__MY_MONO_TIMESTAMP__ <= deadline_time)
    {
        wait.tv_sec  = 0;
        wait.tv_usec = 200;
        FD_ZERO(&read_set);    
        FD_SET(serial_fd_, &read_set);    
        int32_t sel_ret = select(serial_fd_+1, &read_set, NULL, NULL, &wait);    
        if (sel_ret > 0)    
        {    
            int32_t len = ::read(serial_fd_, p_buffer+read_length, max_buffer_len - read_length);
            if(len <= 0 )
            {
                DeviceWarnLog("Read uart data failed, ret:%d, errno:%d\n", len, errno);
                continue;
            }
            DeviceWarnLog("Read uart data length:%d\n", len);
            read_length += len;
            if(read_length >= max_buffer_len || (read_length >= min_expect_len))
            {
                DeviceWarnLog("The uart data buffer is full, return\n");
                break; 
            }
        }
        else if (sel_ret == 0)
        {
            continue;
        }
        else    
        {    
            DeviceWarnLog("Select the uart failed, errno:%d\n", errno);
            break;  
        }
    }
    return read_length;    
}