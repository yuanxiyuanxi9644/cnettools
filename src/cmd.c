/*
 * Command dispatch module
 *
 * Routes commands to appropriate subcommand handlers.
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "cmd.h"

/* Subcommand tables */
extern const cmd_entry_t udp_cmds[];
extern const cmd_entry_t tcp_cmds[];
extern const int num_udp_cmds;
extern const int num_tcp_cmds;

/* Root command table */
static const cmd_entry_t root_cmds[] = {
    {"udp",  "UDP operations (use 'cnettool udp -h' for help)", NULL},
    {"tcp",  "TCP operations (use 'cnettool tcp -h' for help)", NULL},
};

static const int num_root_cmds = sizeof(root_cmds) / sizeof(root_cmds[0]);

static void print_help(const char *prog, const cmd_entry_t *cmds, int count)
{
    printf("Usage: %s <command> [options]\n\n", prog);
    printf("Available commands:\n");
    for (int i = 0; i < count; i++) {
        printf("  %-12s %s\n", cmds[i].name, cmds[i].usage ? cmds[i].usage : "");
    }
}

int cmd_dispatch(int argc, char *argv[], json_value_t *config)
{
    const char *prog = argv[0];
    const char *cmd = argv[0];  /* argv[0] is the command after main() adjustment */

    /* No command specified */
    if (argc < 2 || strcmp(cmd, "-h") == 0) {
        print_help(prog, root_cmds, num_root_cmds);
        return 0;
    }

    /* UDP subcommand group */
    if (strcmp(cmd, "udp") == 0) {
        /* Show udp command list if no subcommand specified */
        if (argc < 2) {
            cmd_print_list(udp_cmds, num_udp_cmds, "udp");
            return 0;
        }
        /* Find and execute UDP subcommand - subcommand is at argv[1] */
        const char *subcmd = argv[1];
        for (int i = 0; i < num_udp_cmds; i++) {
            if (strcmp(subcmd, udp_cmds[i].name) == 0) {
                return udp_cmds[i].handler(argc - 1, argv + 1, config);
            }
        }
        fprintf(stderr, "Unknown UDP command: %s\n", subcmd);
        cmd_print_list(udp_cmds, num_udp_cmds, "udp");
        return 1;
    }

    /* TCP subcommand group */
    if (strcmp(cmd, "tcp") == 0) {
        /* Show tcp command list if no subcommand specified */
        if (argc < 2) {
            cmd_print_list(tcp_cmds, num_tcp_cmds, "tcp");
            return 0;
        }
        /* Find and execute TCP subcommand - subcommand is at argv[1] */
        const char *subcmd = argv[1];
        for (int i = 0; i < num_tcp_cmds; i++) {
            if (strcmp(subcmd, tcp_cmds[i].name) == 0) {
                return tcp_cmds[i].handler(argc - 1, argv + 1, config);
            }
        }
        fprintf(stderr, "Unknown TCP command: %s\n", subcmd);
        cmd_print_list(tcp_cmds, num_tcp_cmds, "tcp");
        return 1;
    }

    fprintf(stderr, "Unknown command: %s\n", cmd);
    print_help(prog, root_cmds, num_root_cmds);
    return 1;
}

void cmd_print_list(const cmd_entry_t *cmds, int count, const char *category)
{
    printf("Usage: cnettool %s <command> [options]\n\n", category);
    printf("Available %s commands:\n", category);
    for (int i = 0; i < count; i++) {
        printf("  %-12s %s\n", cmds[i].name, cmds[i].usage ? cmds[i].usage : "");
    }
    printf("\nUse 'cnettool %s <command> -h' for command-specific help\n", category);
}
