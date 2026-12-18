#pragma once
#include <iostream>
#include <string>
#include <stdint.h>
#include <thread>

#define NELMS(x)                             (sizeof(x)/sizeof(x[0]))
                                            
#define BCD2BIN(x)                           ((((x)>>4)*10)+((x) & 0x0F))
#define BIN2BCD(x)                           ((((unsigned char)(x)/10)<<4)+((unsigned char)(x) % 10))

#define SET_BIT_IN_ARRAY(arr, bitpos)       (arr[(bitpos) >> 3] |= 1 << ((bitpos) & 0x07))
#define CLR_BIT_IN_ARRAY(arr, bitpos)       (arr[(bitpos) >> 3] &= ~(1 << ((bitpos) & 0x07)))
#define IS_BIT_SET_IN_ARRAY(arr, bitpos)    (arr[(bitpos) >> 3] & (1 << ((bitpos) & 0x07)))

#define GET_BITS_BYTE_IN_ARRAY(bitpos)     ((bitpos) >> 3) 
#define GET_BITS_BIT_IN_ARRAY(bitpos)      ((bitpos) & 0x07)

#define GET_LOWEST_N_1(n)                   ((1<<(n))-1)                      
#define GET_NBITS_VAL(val,x1,x2)            (((val)>>(x1)) & GET_LOWEST_N_1((x2)-(x1)+1))
#define HOLE(val, start, end)               ((val) & (~(GET_LOWEST_N_1((end) - (start) + 1) << (start))))
#define FILL(set, start, end)               (((set) & GET_LOWEST_N_1((end) - (start) + 1)) << (start))
#define SET_NBITS_VAL(val, set, start, end) (HOLE(val, start, end) | FILL(set, start, end))


#define SET_BIT_IN_DATA(data, bitpos)       (data |=  (1 << (bitpos)    ))
#define CLR_BIT_IN_DATA(data, bitpos)       (data &=  (~(1 << (bitpos)) ))
#define IS_BIT_SET_IN_DATA(data, bitpos)    (data&(1<<(bitpos)))


#define ROUND_UP(x, align)                 (((int) (x) + (align - 1)) & ~(align - 1))
#define ROUND_DOWN(x, align)               ((int)(x) & ~(align - 1))
#define ALIGNED(x, align)                  (((int)(x) & (align - 1)) == 0)

#ifndef MIN
# define MIN(x,y) ((x)<(y)?(x):(y))
#endif
#ifndef MAX
# define MAX(x,y) ((x)>(y)?(x):(y))
#endif

#define my_ABS(a)    ((a) >0 ? (a) : (-(a)))                    

#define DEV_FLOAT_PI   3.1415926535897932384626433832795
#define DEV_FLOAT_2PI  6.283185307179586476925286766559
#define DEV_FLOAT_LOG2 0.69314718055994530941723212145818

//!!! Look carefully the unit
#define my_usleep(usec)               std::this_thread::sleep_for(std::chrono::microseconds(usec));
//!!! Look carefully the unit
#define my_msleep(msec)               std::this_thread::sleep_for(std::chrono::milliseconds(msec));
//!!! Look carefully the unit
#define my_sleep(sec)                 std::this_thread::sleep_for(std::chrono::seconds(sec));//

////////////////////////////////////////////////////////////////////////////////////////
#include <sys/syscall.h>  
#define gettidv1() syscall(__NR_gettid)  
#define gettidv2() syscall(SYS_gettid)  
////////////////////////////////////////////////////////////////////////////////////////

uint64_t get_local_time_ms(struct timeval *p_tv = NULL);
uint64_t get_mono_time_ms(struct timeval *p_tv = NULL);

uint64_t timeval_2_timestamp(struct timeval *p_tv);
struct timeval timestamp_2_timeval(uint64_t *p_stamp);

double get_float_ms_time(void);
int64_t get_ms_time_elapse(uint64_t base_time);

enum
{
    RET_ERROR   = -1,
    RET_OK      = 0,
    RET_TIMEOUT = 1,
    RET_VALUE_NO_CHANGED = 2,
    RET_LASER_OVER_TEMPERATURE = 3,
    RET_OPEN_FAILED  = 4,
    RET_READ_FAILED  = 5,
    RET_WRITE_FAILED = 6,
};

enum TimerStringFmt
{
    yyyy_mm_dd_HH_MM_SS,
    yyyy_mm_dd,
    HH_MM_SS,
    yyyymmddHHMMSS
};

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// @details get current time in string
///
/// @param name="fmt" : 
/// @param name="curtime" : 
///
/// @return int32_t 
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
int32_t get_cur_str_time(enum TimerStringFmt fmt, char *curtime);

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// @details convert timestamp to string
/// 
/// @param timestamp
/// @param fmt
/// @param curtime
///
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
void convert_timestamp_to_str_time(uint64_t timestamp, enum TimerStringFmt fmt, char *curtime);

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// @details set time
/// 
/// @param "in_dt_str" :   YYYYMMDDhhmmss
///
/// @return  int32_t 
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
int32_t self_set_sys_time(char *in_dt_str);

/**
 * @brief delta time seconds in double by tv0 - tv1
 * 
 * @param tv0 timeval t1
 * @param tv1 timeval t1
 * @return double unit by seconds, >0 tv0>tv1 <0 tv0<tv1 =0 tv0=tv1
 */
double timeval_diff(struct timeval * tv0, struct timeval * tv1);

/**
 * @brief absolutely delta time seconds in double by tv0 - tv1
 * 
 * @param tv0 timeval t1
 * @param tv1 timeval t1
 * @return absolutely double unit by seconds, >0:delta time  =0:tv0=tv1
 */
double timeval_abs_diff(struct timeval * tv0, struct timeval * tv1);

/**
 * @brief get the timeval in double
 * 
 * @param tv timeval structure
 * @return double the second time in double
 */
double timeval_to_double(struct timeval * tv);

/**
 * @brief compare t1 and t2
 * 
 * @param t1 timeval t1
 * @param t2 timeval t2
 * @return int32_t =0:equal +1:t1>t2  -1:t1<t2
 */
int32_t timeval_compare(struct timeval * t1, struct timeval * t2);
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
void make_timeval_time(struct tm src_tm, struct timeval *dst_timeval_time_p);

/**
 * 
 * @details get file size of bytes
 * 
 * @param path   file path
 * 
 * @return unsigned long size bytes of specific file.
 */
int32_t get_file_sz(const char *fn);
uint64_t get_file_mtime(const char *fn);
char *mymemmem(char buffer[],int32_t buf_len, const char tag[], const int32_t taglen);
void memset_int(int32_t *data, int32_t ndata, int32_t num);
void memcpy_int(int32_t *data, int32_t *ndata, int32_t num);

#define DEFAULT_ETH_NAME                       "eth0"
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// @details get mac
/// 
/// @param "eth_name": eth0 or others interface
/// @param "mac" : output buffer
/// @return false-the operation happens error, true-the operation is OK
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
bool get_local_mac(const char *eth_name, char mac[6]);

bool get_local_mac_string(const char *eth_name, char *p_mac_str);

int32_t is_phy_connected(const char *ifname);

/**
 * @brief Get the local eth ip object
 * 
 * @param eth_name eth name
 * @param subnetmask subnetmask 
 * @return int32_t 0:success -1:failed
 */
int32_t get_local_eth_ip(const char *eth_name, char *p_ip_addr);

/**
 * @brief Get the local eth subnetmask object
 * 
 * @param eth_name eth name
 * @param subnetmask subnetmask
 * @return int32_t 0:success -1:failed
 */
int32_t get_local_eth_subnetmask(const char *eth_name, char *subnetmask);

//void my_usleep(int32_t useconds);

void get_current_bin_time(unsigned char *current_time);
void get_current_bcd_time(unsigned char *current_time);
int32_t is_bcd_time_valid(const unsigned char bcdtime[]);
int32_t set_current_bcd_time(const unsigned char set_time[]);

bool is_valid_mac_address(char *p_mac_addr, char *p_std_mac_addr, uint32_t valid_mac_len);
bool is_valid_sn_string(char *p_sn, uint32_t len, uint32_t max_sn_len);

/**
 * @brief Set the cpu affinity object
 * 
 * @param cpu_nr cpu number 
 * @return int32_t -1 failed; 0 success
 */
int32_t set_cpu_affinity(int32_t cpu_nr);

int32_t system_call (std::string call_cmd, const char *func, int32_t line);
#define __SYSTEM_CALL__(cmd)      system_call(cmd, __FUNCTION__, __LINE__)
int32_t run_post_file_command_process(std::string command, int32_t file_length);

template <typename T>
bool is_data_all_xx(const T data[], int32_t len, T x)
{
    int32_t i;
    for(i = 0x00 ; i < len ; i++)
    {
        if(x != data[i]) break;
    }
    if(i >= len) return(true);
    return(false);
}


template <typename T>
bool is_data_grab_xx(const T data[], int32_t len, T xx)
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
        return(false);
    }
    return(true);
}

void run_eth0_static(void);
void run_eth0_dhcp(void);
void kill_eth0_dhcp(void);
int32_t check_ip_addr(const char *addr);
int32_t get_random_mac(char *mac_addr);