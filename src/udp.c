/*
 * UDP send command implementation
 */

#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <time.h>
#include "cmd.h"
#include "json.h"

#define DEFAULT_COUNT 1
#define DEFAULT_INTERVAL_MS 0
#define MODE_FILE "file"
#define MODE_LENGTH "length"

static void print_udp_send_help(void)
{
    printf("Usage: cnettool udp send [options]\n\n");
    printf("Send UDP packets to a destination\n\n");
    printf("Options:\n");
    printf("  -s, --src-ip <addr>    Source IP address\n");
    printf("  -p, --src-port <port>  Source port\n");
    printf("  -d, --dst-ip <addr>    Destination IP address (required)\n");
    printf("  -P, --dst-port <port>  Destination port (required)\n");
    printf("  -f, --file <file>      Payload file (for file mode)\n");
    printf("  -n, --count <num>      Number of packets to send (default: 1)\n");
    printf("  -i, --interval <ms>    Interval between packets in ms (default: 0)\n");
    printf("  -h, --help             Show help\n\n");
    printf("Config file options (use '-c <file>' at command root):\n");
    printf("  mode          \"file\" or \"length\" (default: \"file\")\n");
    printf("  payload_file  Path to payload file (for file mode)\n");
    printf("  payload_size  Payload size in bytes (for length mode)\n");
}

static int parse_port(const char *s)
{
    long port = strtol(s, NULL, 10);
    if (port <= 0 || port > 65535) {
        fprintf(stderr, "Invalid port: %s\n", s);
        return -1;
    }
    return (int)port;
}

static int load_payload(const char *filename, char **out, size_t *out_size)
{
    FILE *fp = fopen(filename, "rb");
    if (!fp) {
        fprintf(stderr, "Cannot open payload file: %s\n", filename);
        return -1;
    }

    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    if (size < 0) {
        fclose(fp);
        return -1;
    }

    char *buf = malloc(size + 1);
    if (!buf) {
        fclose(fp);
        return -1;
    }

    size_t n = fread(buf, 1, size, fp);
    fclose(fp);

    buf[n] = '\0';
    *out = buf;
    *out_size = n;
    return 0;
}

static int generate_length_payload(size_t size, int packet_num, char **out, size_t *out_size)
{
    char *buf = malloc(size);
    if (!buf) {
        fprintf(stderr, "Failed to allocate payload of size %zu\n", size);
        return -1;
    }

    memset(buf, 0, size);
    buf[0] = (char)(packet_num & 0xFF);

    *out = buf;
    *out_size = size;
    return 0;
}

static void msleep(int ms)
{
    struct timespec tv;
    tv.tv_sec = ms / 1000;
    tv.tv_nsec = (ms % 1000) * 1000000L;
    nanosleep(&tv, NULL);
}

int cmd_udp_send(int argc, char *argv[], json_value_t *config)
{
    char src_ip[64] = "0.0.0.0";
    int src_port = 0;
    char dst_ip[64] = "";
    int dst_port = 0;
    char payload_file[256] = "";
    size_t payload_size = 0;
    const char *mode = MODE_FILE;
    int count = DEFAULT_COUNT;
    int interval_ms = DEFAULT_INTERVAL_MS;

    /* Parse arguments */
    for (int i = 0; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_udp_send_help();
            return 0;
        }
    }

    /* Parse config if provided - override with command line options later */
    if (config) {
        json_value_t *udp = json_get(config, "udp");
        if (udp) {
            json_value_t *send = json_get(udp, "send");
            if (send) {
                const char *val;

                val = json_get_string(json_get(send, "dst_ip"), NULL);
                if (val) {
                    strncpy(dst_ip, val, sizeof(dst_ip) - 1);
                    dst_ip[sizeof(dst_ip) - 1] = '\0';
                }

                val = json_get_string(json_get(send, "src_ip"), NULL);
                if (val) {
                    strncpy(src_ip, val, sizeof(src_ip) - 1);
                    src_ip[sizeof(src_ip) - 1] = '\0';
                }

                dst_port = json_get_int(json_get(send, "dst_port"), 0);
                src_port = json_get_int(json_get(send, "src_port"), 0);

                val = json_get_string(json_get(send, "mode"), NULL);
                if (val) {
                    mode = val;
                }

                val = json_get_string(json_get(send, "payload_file"), NULL);
                if (val) {
                    strncpy(payload_file, val, sizeof(payload_file) - 1);
                    payload_file[sizeof(payload_file) - 1] = '\0';
                }

                payload_size = (size_t)json_get_int(json_get(send, "payload_size"), 0);

                count = json_get_int(json_get(send, "count"), DEFAULT_COUNT);
                interval_ms = json_get_int(json_get(send, "interval_ms"), DEFAULT_INTERVAL_MS);
            }
        }
    }

    /* Parse command line options, override config */
    for (int i = 0; i < argc; i++) {
        if (strcmp(argv[i], "-s") == 0 || strcmp(argv[i], "--src-ip") == 0) {
            if (i + 1 >= argc) { fprintf(stderr, "Missing value for %s\n", argv[i]); return 1; }
            strncpy(src_ip, argv[++i], sizeof(src_ip) - 1);
        } else if (strcmp(argv[i], "-p") == 0 || strcmp(argv[i], "--src-port") == 0) {
            if (i + 1 >= argc) { fprintf(stderr, "Missing value for %s\n", argv[i]); return 1; }
            src_port = parse_port(argv[++i]);
            if (src_port < 0) return 1;
        } else if (strcmp(argv[i], "-d") == 0 || strcmp(argv[i], "--dst-ip") == 0) {
            if (i + 1 >= argc) { fprintf(stderr, "Missing value for %s\n", argv[i]); return 1; }
            strncpy(dst_ip, argv[++i], sizeof(dst_ip) - 1);
        } else if (strcmp(argv[i], "-P") == 0 || strcmp(argv[i], "--dst-port") == 0) {
            if (i + 1 >= argc) { fprintf(stderr, "Missing value for %s\n", argv[i]); return 1; }
            dst_port = parse_port(argv[++i]);
            if (dst_port < 0) return 1;
        } else if (strcmp(argv[i], "-f") == 0 || strcmp(argv[i], "--file") == 0) {
            if (i + 1 >= argc) { fprintf(stderr, "Missing value for %s\n", argv[i]); return 1; }
            strncpy(payload_file, argv[++i], sizeof(payload_file) - 1);
        } else if (strcmp(argv[i], "-n") == 0 || strcmp(argv[i], "--count") == 0) {
            if (i + 1 >= argc) { fprintf(stderr, "Missing value for %s\n", argv[i]); return 1; }
            count = atoi(argv[++i]);
            if (count <= 0) count = 1;
        } else if (strcmp(argv[i], "-i") == 0 || strcmp(argv[i], "--interval") == 0) {
            if (i + 1 >= argc) { fprintf(stderr, "Missing value for %s\n", argv[i]); return 1; }
            interval_ms = atoi(argv[++i]);
            if (interval_ms < 0) interval_ms = 0;
        }
    }

    /* Validate required parameters */
    if (dst_ip[0] == '\0') {
        fprintf(stderr, "Error: destination IP is required (--dst-ip or config)\n");
        return 1;
    }
    if (dst_port == 0) {
        fprintf(stderr, "Error: destination port is required (--dst-port or config)\n");
        return 1;
    }

    /* Validate mode and required fields */
    if (strcmp(mode, MODE_LENGTH) == 0) {
        /* Length mode requires payload_size */
        if (payload_size == 0) {
            fprintf(stderr, "Error: payload_size is required for length mode\n");
            return 1;
        }
    } else {
        /* File mode (default) requires payload_file */
        if (payload_file[0] == '\0') {
            fprintf(stderr, "Error: payload_file is required for file mode\n");
            return 1;
        }
    }

    /* Load or generate payload */
    char *payload = NULL;
    size_t current_payload_size;
    if (strcmp(mode, MODE_LENGTH) == 0) {
        if (generate_length_payload(payload_size, 0, &payload, &current_payload_size) != 0) {
            return 1;
        }
    } else {
        if (load_payload(payload_file, &payload, &current_payload_size) != 0) {
            return 1;
        }
    }

    /* Create socket */
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("socket");
        free(payload);
        return 1;
    }

    /* Bind source if specified */
    if (src_port > 0 || src_ip[0] != '\0') {
        struct sockaddr_in src_addr;
        memset(&src_addr, 0, sizeof(src_addr));
        src_addr.sin_family = AF_INET;
        src_addr.sin_port = htons(src_port);
        inet_pton(AF_INET, src_ip[0] ? src_ip : "0.0.0.0", &src_addr.sin_addr);

        if (bind(sock, (struct sockaddr *)&src_addr, sizeof(src_addr)) < 0) {
            perror("bind");
            close(sock);
            free(payload);
            return 1;
        }
    }

    /* Setup destination */
    struct sockaddr_in dst_addr;
    memset(&dst_addr, 0, sizeof(dst_addr));
    dst_addr.sin_family = AF_INET;
    dst_addr.sin_port = htons(dst_port);
    if (inet_pton(AF_INET, dst_ip, &dst_addr.sin_addr) <= 0) {
        fprintf(stderr, "Invalid destination IP: %s\n", dst_ip);
        close(sock);
        free(payload);
        return 1;
    }

    /* Send packets */
    printf("Sending %d UDP packet(s) to %s:%d\n", count, dst_ip, dst_port);
    printf("Payload size: %zu bytes\n", current_payload_size);
    printf("Mode: %s\n", mode);
    if (interval_ms > 0) {
        printf("Interval: %d ms\n", interval_ms);
    }

    int sent = 0;
    for (int i = 0; i < count; i++) {
        /* Regenerate payload for length mode to update packet number */
        if (strcmp(mode, MODE_LENGTH) == 0 && i > 0) {
            free(payload);
            if (generate_length_payload(payload_size, i, &payload, &current_payload_size) != 0) {
                break;
            }
        }
        ssize_t n = sendto(sock, payload, current_payload_size, 0,
                           (struct sockaddr *)&dst_addr, sizeof(dst_addr));
        if (n < 0) {
            perror("sendto");
            break;
        }
        sent++;
        if (interval_ms > 0 && i < count - 1) {
            msleep(interval_ms);
        }
    }

    printf("Sent %d/%d packets successfully\n", sent, count);

    close(sock);
    free(payload);
    return sent == count ? 0 : 1;
}

const cmd_entry_t udp_cmds[] = {
    {"send", "Send UDP packets", cmd_udp_send},
};

const int num_udp_cmds = sizeof(udp_cmds) / sizeof(udp_cmds[0]);
