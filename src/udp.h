/*
 * UDP subcommand handlers
 */

#ifndef UDP_H
#define UDP_H

#include "cmd.h"

extern const cmd_entry_t udp_cmds[];
extern const int num_udp_cmds;

/*
 * UDP send command
 *
 * Usage: cnettool udp send [options]
 *
 * Options:
 *   -c, --config <file>    JSON config file
 *   -s, --src-ip <addr>    Source IP address
 *   -p, --src-port <port>  Source port
 *   -d, --dst-ip <addr>    Destination IP address (required)
 *   -P, --dst-port <port>  Destination port (required)
 *   -f, --file <file>      Payload file (required)
 *   -n, --count <num>      Number of packets to send (default: 1)
 *   -i, --interval <ms>    Interval between packets in ms (default: 0)
 *   -h, --help             Show help
 *
 * If config file is provided, command line options override config values.
 */
int cmd_udp_send(int argc, char *argv[]);

#endif /* UDP_H */
