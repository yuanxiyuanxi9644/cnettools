#ifndef CMD_H
#define CMD_H

#include <stdio.h>

/* Forward declaration for JSON value */
typedef struct json_value json_value_t;

/*
 * Subcommand dispatch table
 * Each subcommand registers its name, usage, and handler function.
 */
typedef struct {
    const char *name;
    const char *usage;
    int (*handler)(int argc, char *argv[], json_value_t *config);
} cmd_entry_t;

/* External subcommand tables */
extern const cmd_entry_t udp_cmds[];
extern const cmd_entry_t tcp_cmds[];

/* External command count */
extern const int num_udp_cmds;
extern const int num_tcp_cmds;

/*
 * Dispatch command to appropriate handler
 *
 * @param argc  Argument count (including subcommand name)
 * @param argv  Argument vector (argv[0] is subcommand name)
 * @param config  Parsed JSON config object (NULL if no config file)
 * @return 0 on success, non-zero on error
 */
int cmd_dispatch(int argc, char *argv[], json_value_t *config);

/*
 * Print subcommand list
 */
void cmd_print_list(const cmd_entry_t *cmds, int count, const char *category);

#endif /* CMD_H */
