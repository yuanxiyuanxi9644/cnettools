/*
 * TCP subcommand handlers
 */

#ifndef TCP_H
#define TCP_H

#include "cmd.h"

extern const cmd_entry_t tcp_cmds[];
extern const int num_tcp_cmds;

int cmd_tcp_connect(int argc, char *argv[]);

#endif /* TCP_H */
