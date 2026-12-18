#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <getopt.h>
#include <unistd.h> 
#include <math.h>
#include <errno.h>

#include <sys/time.h>
#include <time.h>
#include <sys/stat.h>
#ifndef __USE_GNU
#define __USE_GNU
#endif
#include <sched.h>
#include <dirent.h>

#include <net/if.h>        //for struct ifreq
#include <sys/ioctl.h>     //for SIOCGIFHWADDR
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <net/if.h>
#include <netinet/tcp.h>


#include <linux/ethtool.h>
#include <linux/sockios.h>

#include <string>
#include <vector>

#include "misc/misc_func.h"
#include "log/device_log.h"


uint64_t get_local_time_ms(struct timeval *p_tv)
{
    uint64_t sec1 = 0, usec1 =0;
    struct timeval tv;
    uint64_t val1;

    gettimeofday(&tv, NULL);
    sec1  = tv.tv_sec;
    usec1 = tv.tv_usec;
    val1  = sec1*1000;
    val1  = val1 + usec1/1000;
    if(p_tv)
    {
        p_tv->tv_sec  = tv.tv_sec;
        p_tv->tv_usec = tv.tv_usec;
    }
    return val1;
}

uint64_t get_mono_time_ms(struct timeval *p_tv)
{
    struct timespec cur_timespec;
    clock_gettime(CLOCK_MONOTONIC, &cur_timespec);
    if(p_tv)
    {
        p_tv->tv_sec  = cur_timespec.tv_sec;
        p_tv->tv_usec = cur_timespec.tv_nsec/1000;
    }
    return (uint64_t)cur_timespec.tv_sec*1000 + cur_timespec.tv_nsec/1000000;
}

uint64_t timeval_2_timestamp(struct timeval *p_tv)
{
    return (uint64_t)p_tv->tv_sec*1000 + p_tv->tv_usec/1000;
}

struct timeval timestamp_2_timeval(uint64_t *p_stamp_ms)
{
    struct timeval  tmp_time;

    tmp_time.tv_sec  =  (*p_stamp_ms) / 1000;
    tmp_time.tv_usec = ((*p_stamp_ms) * 1000) % 1000000;
    return tmp_time;
}

double get_float_ms_time(void)
{
    uint64_t sec1 = 0, usec1 =0;
    struct timeval tv;
    uint64_t val1;

    gettimeofday(&tv, NULL);
    sec1  = tv.tv_sec;
    usec1 = tv.tv_usec;
    val1  = sec1*1000;
    val1  = val1 + usec1/1000;

    return val1/1000.0;
}

int64_t get_ms_time_elapse(uint64_t base_time)
{
    uint64_t sec = 0, usec =0;
    struct timeval tv;
    uint64_t time_ms;

    gettimeofday(&tv, NULL);
    sec  = tv.tv_sec;
    usec = tv.tv_usec;
    time_ms  = sec*1000;
    time_ms  = time_ms + usec/1000;

    return (int64_t) (time_ms - base_time);
}

void fmt_to_time_string(struct tm *tp, enum TimerStringFmt fmt, char *curtime)
{
    switch (fmt)
    {
    case yyyy_mm_dd_HH_MM_SS:
        sprintf(curtime, "%4d-%02d-%02d_%02d:%02d:%02d", 
                tp->tm_year + 1900, tp->tm_mon + 1, tp->tm_mday, tp->tm_hour, tp->tm_min, tp->tm_sec);
        break;
    case yyyy_mm_dd:
        sprintf(curtime, "%02d-%02d-%02d", 
                tp->tm_year + 1900, tp->tm_mon + 1, tp->tm_mday);
        break;
    case HH_MM_SS:
        sprintf(curtime, "%02d:%02d:%02d", 
                tp->tm_hour, tp->tm_min, tp->tm_sec);
        break;
    case yyyymmddHHMMSS:
        sprintf(curtime, "%04d%02d%02d%02d%02d%02d", 
                tp->tm_year + 1900, tp->tm_mon + 1, tp->tm_mday, tp->tm_hour, tp->tm_min, tp->tm_sec);
        break;
    default:
        break;
    }
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// @details convert timestamp to string
/// 
/// @param timestamp
/// @param fmt
/// @param curtime
///
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void convert_timestamp_to_str_time(uint64_t timestamp, enum TimerStringFmt fmt, char *curtime)
{
    time_t sec        = timestamp/1000;
    //int32_t msec = timestamp - sec;
    struct tm *tp;

    tp=localtime(&sec);
    fmt_to_time_string(tp, fmt, curtime);
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// @details get current time in string
///
/// @param name="fmt" : 
/// @param name="curtime" : 
///
/// @return int32_t 
int32_t get_cur_str_time(enum TimerStringFmt fmt, char *curtime)
{
    time_t t;
    struct tm *tp;
    struct timeval tv;

    if(NULL == curtime)
    {
        return (-1);
    }

    t = time(NULL);
    tp = localtime(&t);
    gettimeofday(&tv, NULL);

    fmt_to_time_string(tp, fmt, curtime);
    return (0);
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// @details set time
/// 
/// @param "in_dt_str" :   YYYYMMDDhhmmss
///
/// @return  int32_t 
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
int32_t self_set_sys_time(char *in_dt_str)  
{  
    struct tm sys_tm;  
    struct timeval sys_tv;  
    struct timezone sys_tz;  
    time_t timep;  
    sscanf(in_dt_str, "%04d%02d%02d%02d%02d%02d", 
           &sys_tm.tm_year, &sys_tm.tm_mon, &sys_tm.tm_mday, 
           &sys_tm.tm_hour, &sys_tm.tm_min, &sys_tm.tm_sec); 
    if( sys_tm.tm_year <= 0 && sys_tm.tm_mon <= 0 && sys_tm.tm_mday <= 0)
    {
        DeviceWarnLog("read system time error \n");
        return (-1);
    }
    sys_tm.tm_sec  = sys_tm.tm_sec;  
    sys_tm.tm_min  = sys_tm.tm_min;  
    sys_tm.tm_hour = sys_tm.tm_hour;  
    sys_tm.tm_mday = sys_tm.tm_mday;  
    sys_tm.tm_mon  = sys_tm.tm_mon - 1;  
    sys_tm.tm_year = sys_tm.tm_year - 1900;  
  
    timep = mktime(&sys_tm);  
    sys_tv.tv_sec = timep;  
    sys_tv.tv_usec = 0;  

    sys_tz.tz_minuteswest = 480;
    sys_tz.tz_dsttime     = 0;

    DeviceInfoLog("set system %d-%d-%d %d:%d:%d %d:%d\n", 
           sys_tm.tm_year, sys_tm.tm_mon, sys_tm.tm_mday, sys_tm.tm_hour, 
           sys_tm.tm_min, sys_tm.tm_sec, sys_tz.tz_minuteswest, sys_tz.tz_dsttime);

    if(settimeofday (&sys_tv, &sys_tz) < 0)  
    {  
        DeviceWarnLog("set system datetime error! \n");  
        return -1;
    }
    DeviceInfoLog("set system success! \n");
    return 0;  
}

/**
 * @brief delta time seconds in double by tv0 - tv1
 * 
 * @param tv0 timeval t1
 * @param tv1 timeval t1
 * @return double unit by seconds, >0:tv0>tv1 <0:tv0<tv1 =0:tv0=tv1
 */
double timeval_diff(struct timeval * tv0, struct timeval * tv1)
{
    double time1, time2;
    
    time1 = tv0->tv_sec*1.0 + (tv0->tv_usec / 1000000.0);
    time2 = tv1->tv_sec*1.0 + (tv1->tv_usec / 1000000.0);

    time1 = time1 - time2;

    return time1;
}

/**
 * @brief absolutely delta time seconds in double by tv0 - tv1
 * 
 * @param tv0 timeval t1
 * @param tv1 timeval t1
 * @return absolutely double unit by seconds, >0:delta time  =0:tv0=tv1
 */
double timeval_abs_diff(struct timeval * tv0, struct timeval * tv1)
{
    double delta_time = timeval_diff(tv0, tv1);
    if (delta_time < 0)
        delta_time = -delta_time;
    
    return delta_time;
}

/**
 * @brief get the timeval in double
 * 
 * @param tv timeval structure
 * @return double the second time in double
 */
double timeval_to_double(struct timeval * tv)
{
    double double_time;
    double_time = tv->tv_sec*1.0 + (tv->tv_usec / 1000000.0);
    return double_time;
}

/**
 * @brief compare t1 and t2
 * 
 * @param t1 timeval t1
 * @param t2 timeval t2
 * @return int32_t =0:equal +1:t1>t2  -1:t1<t2
 */
int32_t timeval_compare(struct timeval * t1, struct timeval * t2)
{
    if (t1->tv_sec == t2->tv_sec)
    {
        return (t1->tv_usec == t2->tv_usec) ? 0 :
                (t1->tv_usec > t2->tv_usec) ? 1 : -1;
    }

    return (t1->tv_sec > t2->tv_sec) ? 1 : -1;
}

/**
 * @brief convert YYMMDDhhmmss to format of sec.usec 
 * 
 * @param src_tm [in]
 *            int32_t tm_sec;			 Seconds.	[0-60] (1 leap second)
 *            int32_t tm_min;			 Minutes.	[0-59] 
 *            int32_t tm_hour;			 Hours.	[0-23] 
 *            int32_t tm_mday;			 Day.		[1-31] 
 *            int32_t tm_mon;			 Month.	[1-12] 
 *            int32_t tm_year;			 Year [1900-9999]
 * @param dst_timeval_time_p [out]
 */
void make_timeval_time(struct tm src_tm, struct timeval *dst_timeval_time_p)
{
    src_tm.tm_sec  = src_tm.tm_sec;  
    src_tm.tm_min  = src_tm.tm_min;  
    src_tm.tm_hour = src_tm.tm_hour;  
    src_tm.tm_mday = src_tm.tm_mday;  
    src_tm.tm_mon  = src_tm.tm_mon - 1;   // 0 - 11
    src_tm.tm_year = src_tm.tm_year - 1900;  // N - 1900
    
    time_t timep = mktime(&src_tm); 
    dst_timeval_time_p->tv_sec  = timep; 
    dst_timeval_time_p->tv_usec = 0; 
}

/**
 * 
 * @details get file size of bytes
 * 
 * @param path   file path
 * 
 * @return unsigned long size bytes of specific file.
 */
int32_t get_file_sz(const char *fn)
{
    struct stat buf;
    if (stat(fn,&buf) != 0x00)
    {
        return(-1);
    }
    return(buf.st_size);
}

uint64_t get_file_mtime(const char *fn)
{
    struct stat buf;
    if (stat(fn, &buf) != 0x00)
    {
        return(0);
    }
    return(buf.st_mtime);
}

char *mymemmem(char buffer[],int32_t buf_len, const char tag[], const int32_t taglen)
{
    int32_t i = 0x00,j= 0x00;

    if(taglen > buf_len)
    {
        return(NULL);
    }
    while((i < buf_len)&&( j < taglen))
    {
        if(buffer[i] == tag[j])
        {
            i++; j++;
        }
        else
        {
            i = i - j + 1;
            j = 0x00;
        }
    }
    if(j >= taglen)
    {
        return(&buffer[i-j]);
    }
    return(NULL);
}

void memset_int(int32_t *data, int32_t ndata, int32_t num)
{
    int32_t i;
    for (i = 0;i < num; i++)
    {
        data[i] = ndata;
    }
}

void memcpy_int(int32_t *data, int32_t *ndata, int32_t num)
{
    int32_t i;
    for (i = 0; i < num; i++)
    {
        data[i] = ndata[i];
    }
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// @details get mac
/// 
/// @param "eth_name": eth0 or others interface
/// @param "mac" : output buffer
/// @return false-the operation happens error, true-the operation is OK
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
bool get_local_mac(const char *eth_name, char mac[6])
{
    struct ifreq ifreq;
    int32_t sock;

    memset(mac, 0, 6);
    if ((sock = socket (AF_INET, SOCK_STREAM, 0)) < 0)
    {
        DeviceWarnLog ("Create socket failed, errno=%d\n", errno);
        return false;
    }
    strcpy (ifreq.ifr_name, eth_name);    //Currently, only get eth0

    if (ioctl (sock, SIOCGIFHWADDR, &ifreq) < 0)
    {
        DeviceWarnLog ("Get hw address failed, errno=%d\n", errno);
        return false;
    }
    close (sock);
    mac[0] = ifreq.ifr_hwaddr.sa_data[0];
    mac[1] = ifreq.ifr_hwaddr.sa_data[1];
    mac[2] = ifreq.ifr_hwaddr.sa_data[2];
    mac[3] = ifreq.ifr_hwaddr.sa_data[3];
    mac[4] = ifreq.ifr_hwaddr.sa_data[4];
    mac[5] = ifreq.ifr_hwaddr.sa_data[5];
    return true;
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// @details get mac as string
/// 
/// @param "eth_name":eth0 or others interface
/// @param "p_mac_str": the buffer to store mac address
/// @return false-the operation happens error, true-the operation is OK
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
bool get_local_mac_string(const char *eth_name, char *p_mac_str)
{
    char mac[6]={0};
    if(!get_local_mac(eth_name, mac))
    {
        return false;
    }
    sprintf(p_mac_str, "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    return true;
}

/**
 * @brief Get the local eth ip object
 * 
 * @param eth_name eth name
 * @param subnetmask subnetmask 
 * @return int32_t 0:success -1:failed
 */
int32_t get_local_eth_ip(const char *eth_name, char *p_ip_addr)
{
    int32_t sock = 0;
    struct sockaddr_in sin;
    struct ifreq ifr;

    sock = socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    if (sock == -1)
    {
        return RET_ERROR;
    }
    strncpy(ifr.ifr_name, eth_name, IFNAMSIZ);
    ifr.ifr_name[IFNAMSIZ - 1] = 0;

    if (ioctl(sock, SIOCGIFADDR, &ifr) < 0)
    {
        close(sock);
        return RET_ERROR;
    }
    else
    {
        memcpy(&sin, &ifr.ifr_addr, sizeof(sin));
        memcpy(p_ip_addr, (char *)inet_ntoa(sin.sin_addr), 16);
    }
    close(sock);
    return RET_OK;
}

/**
 * @brief Get the local eth subnetmask object
 * 
 * @param eth_name eth name
 * @param subnetmask subnetmask
 * @return int32_t 0:success -1:failed
 */
int32_t get_local_eth_subnetmask(const char *eth_name, char *subnetmask)
{
    int32_t sock = 0;
    struct sockaddr_in sin;
    struct ifreq ifr;

    sock = socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    if (sock == -1)
    {
        return RET_ERROR;
    }
    strncpy(ifr.ifr_name, eth_name, IFNAMSIZ);
    ifr.ifr_name[IFNAMSIZ - 1] = 0;

    //get the subnetmask of this interface
    if (ioctl(sock, SIOCGIFNETMASK, &ifr))
    {
        close(sock);
        return RET_ERROR;
    }
    else
    {
        memcpy(&sin, &ifr.ifr_netmask, sizeof(sin));
        memcpy(subnetmask, (char *)inet_ntoa(sin.sin_addr), 16);
    }
    close(sock);
    return RET_OK;
}

void get_current_bin_time(unsigned char *current_time)       
{
    time_t t;
    struct tm *tp;
    struct timeval tv;

    if(NULL == current_time)
    {
        return;
    }

    t = time(NULL);
    tp = localtime(&t);
    gettimeofday(&tv, NULL);

    current_time[0] = tp->tm_sec; //SS
    current_time[1] = tp->tm_min; //MM
    current_time[2] = tp->tm_hour; //HH 
    current_time[3] = tp->tm_mday; //dd
    current_time[4] = tp->tm_mon + 1; //mm
    current_time[5] = tp->tm_year + 1900 - 2000; //yy
}

void get_current_bcd_time(unsigned char *current_time)
{
    unsigned char buffer[6];
    get_current_bin_time(buffer);
    current_time[0] = BIN2BCD(buffer[0]);
    current_time[1] = BIN2BCD(buffer[1]);
    current_time[2] = BIN2BCD(buffer[2]);
    current_time[3] = BIN2BCD(buffer[3]);
    current_time[4] = BIN2BCD(buffer[4]);
    current_time[5] = BIN2BCD(buffer[5]);
}

int32_t is_data_all_bcd(const unsigned char data[], int32_t len )
{
    int32_t i;
    for(i = 0x00 ; i < len ; i++)
    {
        if(((data[i] & 0x0F) > 0x09)||((data[i] & 0xF0) > 0x90)) break;
    }
    if(i >= len) return(0x01);
    return(0x00);
}


int32_t is_data_grab_xx_int(const int32_t data[], int32_t len, int32_t xx)
{
    int32_t i;

    for(i = 0x00; i < len; i++)
    {
        if(xx == data[i])
        {
            break;
        }
    }
    if(i >= len)
    {
        return(0x00);
    }

    return(0x01);
}

int32_t is_bcd_time_valid(const unsigned char bcdtime[])
{
    const unsigned char MONTH_MAX_DAY[12]={31,28,31,30,31,30,31,31,30,31,30,31};
    const unsigned char maxvalues[]={0x59,0x59,0x23,0x31,0x12,0x99};
    int32_t i;
    unsigned char dd,mm,yy;
    if(!is_data_all_bcd(bcdtime,0x06)) return(0x00);
    for(i = 0x00 ; i < 0x06  ;i++)
    {
        if(bcdtime[i] > maxvalues[i])  return(0x00);
    }
    if(0x00 == bcdtime[3]) return(0x00);
    if(0x00 == bcdtime[4]) return(0x00);

    dd = BCD2BIN(bcdtime[3]);
    mm = BCD2BIN(bcdtime[4]);
    yy = BCD2BIN(bcdtime[5]);
    if((mm == 2) && ((yy % 4) == 0))
    {
        if(dd > MONTH_MAX_DAY[mm-1]+1) return(0x00);
    }
    else
        if(dd > MONTH_MAX_DAY[mm-1])   return(0x00);

    return(0x01);
}

void bcd_time_to_bin_time(unsigned char *time)
{
    int32_t i;
    for(i = 0; i < 6; i++)
        time[i] = BCD2BIN(time[i]);
}

void _set_sys_time(const unsigned char currenttime[])
{
    struct timeval tv;
    struct timezone tz;
    struct tm tm1;
    time_t t1;

    tm1.tm_sec  = currenttime[0];
    tm1.tm_min  = currenttime[1];
    tm1.tm_hour = currenttime[2];
    tm1.tm_mday = currenttime[3];
    tm1.tm_mon  = currenttime[4]-1;
    tm1.tm_year = currenttime[5]+100;
    t1 =mktime(&tm1);
    gettimeofday(&tv,&tz);
    tv.tv_usec = 0;
    tv.tv_sec = t1;
    settimeofday(&tv,&tz);
    return;
}

int32_t set_current_bcd_time(const unsigned char set_time[])
{
    unsigned char tmp_time[6];

    memcpy(tmp_time,set_time,6);

    if (!is_bcd_time_valid(tmp_time))
    {
        DeviceInfoLog("write time : invalid\n");
        return RET_ERROR;
    }

    bcd_time_to_bin_time(tmp_time);
    _set_sys_time(tmp_time);
    return RET_OK;
}

/**
 * @brief Set the cpu affinity object
 * 
 * @param cpu_nr cpu number 
 * @return int32_t -1 failed; 0 success
 */
int32_t set_cpu_affinity(int32_t cpu_nr)
{
    cpu_set_t mask;
    CPU_ZERO(&mask);
 
    CPU_SET(cpu_nr,&mask);
    DeviceInfoLog("Set thread ID:%ld, cpu_nr = %02x\n", gettidv1(), cpu_nr);
    if(pthread_setaffinity_np(pthread_self() ,sizeof(mask), &mask) < 0)
    {
        DeviceWarnLog("Set affinity error:%d\n", errno);
        return RET_ERROR;
    }
    return RET_OK;
}

bool is_valid_mac_address(char *p_mac_addr, char *p_std_mac_addr, uint32_t valid_mac_len)
{
    if(strlen(p_mac_addr) != (valid_mac_len - 1))
    {
        DeviceWarnLog("The mac address length is eror\n");
        return false;
    }
    char mac_addr[valid_mac_len] = {0};
    memcpy(mac_addr, p_mac_addr, (valid_mac_len - 1));
    for (uint8_t i=0; i<strlen(mac_addr); i++)
    {
        if(i%3 == 2)
        {
            if(
                mac_addr[i] != ':' 
                // && mac_addr[i] != '-'
                )
            {
                DeviceWarnLog("The mac address format delimiter is error\n");
                return false;
            }
        }
        else
        {
            if(!isxdigit(mac_addr[i]))
            {
                DeviceWarnLog("The mac address format is error\n");
                return false;
            }
        }
    }
    int32_t comp_cnt1 = 0, comp_cnt2 = 0;
    uint8_t mac_size = valid_mac_len/3;
    uint32_t mac_addr_array1[mac_size]={0};
    uint32_t mac_addr_array2[mac_size]={0};
    comp_cnt1 = sscanf(mac_addr, "%02x:%02x:%02x:%02x:%02x:%02x", 
                    &mac_addr_array1[0], &mac_addr_array1[1], &mac_addr_array1[2],
                    &mac_addr_array1[3], &mac_addr_array1[4], &mac_addr_array1[5]);
    comp_cnt2 = sscanf(mac_addr, "%02x-%02x-%02x-%02x-%02x-%02x", 
                    &mac_addr_array2[0], &mac_addr_array2[1], &mac_addr_array2[2],
                    &mac_addr_array2[3], &mac_addr_array2[4], &mac_addr_array2[5]);
    if(comp_cnt1 != mac_size && comp_cnt2 != mac_size)
    {
        DeviceWarnLog("It is format input error cnt1:%d cnt2:%d\n", comp_cnt1, comp_cnt2);
        return false;
    }
    uint32_t *p_mac_addr_array=NULL;
    if(comp_cnt1 == mac_size)
    {
        p_mac_addr_array = mac_addr_array1;
    }
    else
    {
        p_mac_addr_array = mac_addr_array2;
    }

    uint32_t zero_val = 0x00, ff_val = 0xff;
    if(is_data_all_xx(p_mac_addr_array, mac_size, zero_val) || is_data_all_xx(p_mac_addr_array, mac_size, ff_val))
    {
        DeviceWarnLog("The mac should not be all 0x00 or 0xFF\n");
        return false;
    }
    if(p_mac_addr_array[0]&0x01)
    {
        DeviceWarnLog("The 8th bit should be zero in mac address\n");
        return false;
    }
    for(uint8_t i=0; i<mac_size; i++)
    {
        if (p_mac_addr_array[i]>UINT8_MAX)
        {
            DeviceWarnLog("The mac address value should in range of 0x00 to 0xFF\n");
            return false;
        }
    }
    if(p_std_mac_addr)
    {
        // sprintf(p_std_mac_addr, "%02X:%02X:%02X:%02X:%02X:%02X",  
        //             p_mac_addr_array[0], p_mac_addr_array[1], p_mac_addr_array[2],
        //             p_mac_addr_array[3], p_mac_addr_array[4], p_mac_addr_array[5]);
        memcpy(p_std_mac_addr, mac_addr, valid_mac_len);
        DeviceInfoLog("The std mac addr:%s\n", p_std_mac_addr);
    }

    return true;
}

bool is_valid_sn_string(char *p_sn, uint32_t len, uint32_t max_sn_len)
{
    if(len > max_sn_len)
    {
        DeviceWarnLog("The sn length:%d is error\n", len);
        return false;
    }
    if(len == max_sn_len && ((p_sn[len-1]) != 0x00))
    {
        DeviceWarnLog("The sn format is error with length:%d and last character:0x%02X not zero\n", len, p_sn[len-1]);
        return false;
    }
    int32_t tail_index = -1;
    bool find_lower = false;
    bool find_upper = false;
    for(int32_t i=len-1; i>=0; i--)
    {
        if(p_sn[i] != 0x00)
        {
            if(tail_index < 0)
            {
                tail_index = i;//Find the tail index
            }
        }
        if(p_sn[i] == 0x00 && tail_index > 0)
        {
            DeviceWarnLog("Check sn tail invalid\n");
            return false;
        }
        if(p_sn[i] != 0x00)
        {
            bool valid_char  =  false;
            if( (   (p_sn[i] >= 'a') && (p_sn[i] <= 'z')) 
                || ((p_sn[i] >= 'A') && (p_sn[i] <= 'Z')) 
                // ||  (p_sn[i] == '_') 
                || ((p_sn[i] >= '0') && (p_sn[i] <= '9')))
            {
                valid_char  = true;
            }
            if(!valid_char)
            {
                DeviceWarnLog("Check sn character invalid , with index=%d, value=0x%02X\n", i, p_sn[i]);
                return false;
            }
            if (p_sn[i]>='a' && (p_sn[i]<='z'))
            {
                find_lower = true;
            }
            if (p_sn[i]>='A' && (p_sn[i]<='Z'))
            {
                find_upper = true;
            }
            if(find_upper && find_lower)
            {
                DeviceWarnLog("Check sn invalid where it's mixed by lower/upper\n");
                return false;
            }
        }
    }
    return true;
}

int32_t system_call (std::string call_cmd, const char *func, int32_t line)
{
    DeviceInfoLog("Run cmd[%s,%d]:%s\n", func, line, call_cmd.c_str());
    return system(call_cmd.c_str());
}

static std::string trim_string(const std::string& str) 
{
    // Find the first character position after excluding leading blank spaces
    const size_t first = str.find_first_not_of(' '); 
     // If all characters are spaces, return an empty string
    if (std::string::npos == first) 
    { 
        return ""; 
    }
    // Find the first character position from the end excluding trailing blank spaces
    const size_t last = str.find_last_not_of(' ');
    // Return the trimmed substring
    return str.substr(first, (last - first + 1));
}
int32_t run_post_file_command_process(std::string command, int32_t file_length)
{
    char buffer[0x400] = {0};

    DeviceInfoLog("Run the command:%s\n", command.data());
    FILE* pipe = popen(command.c_str(), "r");
    if (!pipe) 
    {
        DeviceInfoLog("Popen the command failed\n");
        return RET_ERROR;
    }

    std::vector<std::string> results;
    results.clear();
    uint32_t rep_i = 0;
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) 
    {
        std::string line(buffer);
        line.erase(line.find_last_not_of("\n") + 1); 
        if (!line.empty()) 
        {
            DeviceInfoLog("Get a response, index:%u, content:[%s]\n", rep_i, line.data());
            results.push_back(line);
        }
    }
    pclose(pipe);

    if (results.size() == 1)
    {
        std::string result = results.at(0);
        result = trim_string(result);
        std::string expected_result = std::to_string(file_length);
        DeviceInfoLog("Get a response:[%s], and the expected:[%s]\n", result.data(), expected_result.data());
        if (expected_result != result)
        {
            DeviceInfoLog("Get a error response\n");
            return RET_ERROR;
        }
    }
    else
    {
        DeviceInfoLog("Get a error response\n");
        return RET_ERROR;
    }

    return RET_OK;                 
}

int32_t is_phy_connected(const char *ifname)
{
    int32_t skfd = -1;
 
	/* Open a socket. */
	if ((skfd = socket( AF_INET, SOCK_DGRAM, 0 ) ) < 0 )
	{
		DeviceWarnLog("The operation of socket error\n");
        return false;
	}

    struct ifreq ifr;
    memset(&ifr,0,sizeof(ifreq));
    uint16_t *data, mii_val;
    unsigned phy_id;
 
    /* Get the vitals from the interface. */
    // strncpy(ifr.ifr_name, ifname, IFNAMSIZ);
    strcpy(ifr.ifr_name, ifname);
 
    if (ioctl(skfd, SIOCGMIIPHY, &ifr) < 0)
    {
        DeviceWarnLog("The option of SIOCGMIIPHY on %s failed: %s\n", ifname, strerror(errno));
        close(skfd);
        return false;
    }
 
    data = (uint16_t *)(&ifr.ifr_data);
    phy_id = data[0]; phy_id = phy_id;
    data[1] = 1;
 
    if (ioctl(skfd, SIOCGMIIREG, &ifr) < 0)
    {
        DeviceWarnLog("The option of SIOCGMIIREG on %s failed: %s\n", ifr.ifr_name, strerror(errno));
        close(skfd);
        return false;
    }
    close(skfd);
 
    mii_val = data[3];
    DeviceWarnLog("The register value of phy=%d\n", mii_val);
    return true;
}

void run_eth0_static(void)
{
    __SYSTEM_CALL__("(ifconfig eth0 up) &");
}

void run_eth0_dhcp(void)
{
    __SYSTEM_CALL__("(udhcpc -q -i eth0) &");
    __SYSTEM_CALL__("sleep 0.5");
}

void kill_eth0_dhcp(void)
{
    __SYSTEM_CALL__("killall -9 udhcpc");
    __SYSTEM_CALL__("killall -9 udhcpc");
}


#define MAC_ADDR_LENGTH 12
#define FMT_MAC_ADDR_LEN (MAC_ADDR_LENGTH + 5)

const uint8_t HEX_CHAR[16] = {'0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C',
                             'D', 'E', 'F'};
uint8_t gen_mac_addr[MAC_ADDR_LENGTH];
uint8_t fmt_mac_addr[FMT_MAC_ADDR_LEN] = {'0', '0', ':', '0', '0', ':', '0', '0', ':',
                                              '0', '0', ':', '0', '0', ':', '0', '0'};

int32_t rand_next(int32_t left, int32_t right)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    srand(tv.tv_usec);

    return rand() % (right - left + 1) + left;
}

int32_t get_random_mac(char *mac_addr)
{
    int32_t iLoop = 0;
    int32_t index = 0;

    for (iLoop = 0; iLoop < MAC_ADDR_LENGTH; iLoop++)
    {
        index = rand_next(0, 15);

        if (1 == iLoop)
        {
            gen_mac_addr[iLoop] = '0';
        }
        else
        {
            gen_mac_addr[iLoop] = HEX_CHAR[index];
        }
    }

    for (iLoop = 0, index = 0; iLoop < MAC_ADDR_LENGTH; iLoop++, index++)
    {
        if (fmt_mac_addr[index] != ':')
        {
            fmt_mac_addr[index] = gen_mac_addr[iLoop];
        }
        else
        {
            index++;
            fmt_mac_addr[index] = gen_mac_addr[iLoop];
        }
    }

    memcpy(mac_addr, fmt_mac_addr, 17);

    DeviceInfoLog("Get MAC address:%s \n", mac_addr);

    return 0;
}

int32_t check_ip_addr(const char *addr)
{
    in_addr_t ret;

    ret = inet_addr(addr);

    if (INADDR_NONE == (in_addr_t)ret)
    {
        DeviceInfoLog("Checked IP:%s is illegal\n", addr?addr:"Null");
        return -1;
    }
    else
    {
        DeviceInfoLog("Input IP:%s is legal\n", addr);
        return 0;
    }
}
