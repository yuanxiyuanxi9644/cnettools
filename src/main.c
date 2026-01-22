/*
 * cnettool - Pure C Network Testing Tool
 *
 * Usage: cnettool [options] <command> [options]
 *
 * Global Options:
 *   -c, --config <file>    Configuration file
 *
 * Commands:
 *   udp send    Send UDP packets
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "cmd.h"
#include "config.h"

#define PROGRAM_NAME "cnettool"
#define VERSION "1.0.0"

static void print_version(void)
{
    printf("%s v%s\n", PROGRAM_NAME, VERSION);
}

static void print_usage(const char *prog)
{
    printf("Usage: %s [options] <command> [options]\n\n", prog);
    printf("Global options:\n");
    printf("  -c, --config <file>    Configuration file\n");
    printf("\nCommands:\n");
    printf("  udp send    Send UDP packets\n");
    printf("  tcp connect TCP connection test\n");
    printf("\nUse '%s <command> -h' for command-specific help\n", prog);
}

int main(int argc, char *argv[])
{
    const char *config_file = NULL;
    json_value_t *config = NULL;

    /* Parse global options - stop at first non-option (command name) */
    int i = 1;
    while (i < argc && argv[i][0] == '-') {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        }

        if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--version") == 0) {
            print_version();
            return 0;
        }

        if ((strcmp(argv[i], "-c") == 0 || strcmp(argv[i], "--config") == 0) && i + 1 < argc) {
            config_file = argv[++i];
            i++;
            continue;
        }

        /* Unknown option - skip it */
        i++;
    }

    /* Need at least a command */
    if (i >= argc) {
        print_usage(argv[0]);
        return 1;
    }

    /* Parse config file if provided */
    if (config_file) {
        FILE *fp = fopen(config_file, "r");
        if (!fp) {
            fprintf(stderr, "Cannot open config file: %s\n", config_file);
            return 1;
        }
        config = json_parse_file(fp);
        fclose(fp);
        if (!config) {
            fprintf(stderr, "Failed to parse config file: %s\n", config_file);
            return 1;
        }
    }

    /* Dispatch to subcommand - skip global options by adjusting argv */
    int ret = cmd_dispatch(argc - i, argv + i, config);

    /* Cleanup */
    if (config) {
        json_free(config);
    }

    return ret;
}
