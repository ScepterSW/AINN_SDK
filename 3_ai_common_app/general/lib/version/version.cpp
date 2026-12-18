#include <string>
#include "log/device_log.h"
#include "version.h"

/*This file is used to define those the basic structure which will be voted by other modules*/

__attribute__((unused))  static constexpr char sw_ver_header[] = "AI_COMMON_R_";
__attribute__((unused))  static constexpr char sw_ver_trail[] = "_B01";//tr-trial

static constexpr char sw_date[8+1] = 
{
// YY year
__DATE__[7], __DATE__[8], __DATE__[9], __DATE__[10],

// First month letter, Oct Nov Dec = '1' otherwise '0'
(__DATE__[0] == 'O' || __DATE__[0] == 'N' || __DATE__[0] == 'D') ? '1' : '0',

// Second month letter
(__DATE__[0] == 'J') ? ( (__DATE__[1] == 'a') ? '1' :       // Jan, Jun or Jul
((__DATE__[2] == 'n') ? '6' : '7') ) :
(__DATE__[0] == 'F') ? '2' :                                // Feb
(__DATE__[0] == 'M') ? (__DATE__[2] == 'r') ? '3' : '5' :   // Mar or May
(__DATE__[0] == 'A') ? (__DATE__[1] == 'p') ? '4' : '8' :   // Apr or Aug
(__DATE__[0] == 'S') ? '9' :                                // Sep
(__DATE__[0] == 'O') ? '0' :                                // Oct
(__DATE__[0] == 'N') ? '1' :                                // Nov
(__DATE__[0] == 'D') ? '2' :                                // Dec
0,

// First day letter, replace space with digit
__DATE__[4]==' ' ? '0' : __DATE__[4],

// Second day letter
__DATE__[5],

'\0'
};

void print_version(void)
{
    std::string sw_ver;
    sw_ver = std::string(sw_ver_header) + sw_date + std::string(sw_ver_trail);
    DeviceInfoLog("soft version: %s \n", sw_ver.data());
}

std::string get_firmware_version(void)
{
    char sw_ver[64] = {0};
    char data[32]   = {0};
    std::string compile_time(sw_date);
    uint32_t copy_len = std::min(compile_time.length(), sizeof(data)-1);
    memcpy(data, compile_time.data(), copy_len);
    data[8] = '\0';
    sprintf(sw_ver, "%s%s%s", sw_ver_header, data, sw_ver_trail);
    return std::string(sw_ver);
}

std::string get_compile_time(void)
{
    return std::string(sw_date);
}
