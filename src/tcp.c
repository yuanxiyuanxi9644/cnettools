/*
 * TCP command implementation
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include "cmd.h"

static void print_tcp_connect_help(void)
{
    printf("Usage: cnettool tcp connect [options]\n\n");
    printf("Establish TCP connection\n\n");
    printf("Options:\n");
    printf("  -h, --help    Show help\n");
}

int cmd_tcp_connect(int argc, char *argv[], json_value_t *config)
{
    (void)config;  /* Reserved for future use */
    for (int i = 0; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_tcp_connect_help();
            return 0;
        }
    }

    printf("TCP connect command not implemented yet\n");
    return 0;
}

const cmd_entry_t tcp_cmds[] = {
    {"connect", "TCP connection test", cmd_tcp_connect},
};

const int num_tcp_cmds = sizeof(tcp_cmds) / sizeof(tcp_cmds[0]);
