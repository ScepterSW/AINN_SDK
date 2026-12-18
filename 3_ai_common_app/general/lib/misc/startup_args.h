#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdbool.h>
#include <sys/types.h>
#include <unistd.h>
#include <ctype.h>
#include <inttypes.h>

enum SendDataWays
{
    TCP,
    UART485,
};

class StartupParameter
{
public:
    static StartupParameter &instance()
    {
        static StartupParameter single_para;
        return single_para;
    }
    SendDataWays send_data_ways = TCP;//0-tcp,1-uart485
private:
};

void parse_startup_args(int argc, char **argv);
