#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdbool.h>
#include <sys/types.h>
#include <unistd.h>
#include <ctype.h>
#include <inttypes.h>

#include <getopt.h>

#include "log/device_log.h"
#include "startup_args.h"


static void usage_tip(FILE *fp, int argc, char **argv) 
{
    fprintf(fp, "Usage: %s [options]\n"
                "Version %s\n"
                "Options:\n"
                "-m | --mode         Send data mode is uart485\n"
                "-h | --help         For help \n"
                "\n",
                argv[0], "V1.0");
}

static const char short_options[] = "mh";
static const struct option long_options[] = 
{
    {"mode", no_argument, NULL, 'm'},
    {"help", no_argument, NULL, 'h'},
    {0, 0, 0, 0}
};

void parse_startup_args(int argc, char **argv) 
{
    for (;;) 
    {
        int idx;
        int c;
        c = getopt_long(argc, argv, short_options, long_options, &idx);
        if (-1 == c)
        {
            break;
        }
        switch (c) 
        {
            case 0: /* getopt_long() flag */
                break;
                
            case 'm':
                {
                    StartupParameter::instance().send_data_ways = UART485;
                }
                break;
            case 'h':
            default:
                {
                    usage_tip(stderr, argc, argv);
                    exit(EXIT_FAILURE);
                }
                break;
        }
    }
}
