/*
 * Configuration file loader implementation
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"

int config_init(config_t *cfg, const char *filename)
{
    if (!cfg) return -1;
    cfg->loaded = 0;
    cfg->root = NULL;
    if (filename) {
        strncpy(cfg->filename, filename, sizeof(cfg->filename) - 1);
        cfg->filename[sizeof(cfg->filename) - 1] = '\0';
    } else {
        cfg->filename[0] = '\0';
    }
    return 0;
}

int config_load(config_t *cfg, const char *filename)
{
    if (!cfg || !filename) return -1;

    config_free(cfg);

    FILE *fp = fopen(filename, "r");
    if (!fp) {
        fprintf(stderr, "Cannot open config file: %s\n", filename);
        return -1;
    }

    cfg->root = json_parse_file(fp);
    fclose(fp);

    if (!cfg->root) {
        fprintf(stderr, "Failed to parse config file: %s\n", filename);
        return -1;
    }

    strncpy(cfg->filename, filename, sizeof(cfg->filename) - 1);
    cfg->filename[sizeof(cfg->filename) - 1] = '\0';
    cfg->loaded = 1;

    return 0;
}

int config_get_udp_send(const config_t *cfg, udp_send_config_t *out)
{
    if (!cfg || !cfg->loaded || !out) return -1;

    json_value_t *udp = json_get(cfg->root, "udp");
    if (!udp) {
        fprintf(stderr, "Config: missing 'udp' section\n");
        return -1;
    }

    json_value_t *send = json_get(udp, "send");
    if (!send) {
        fprintf(stderr, "Config: missing 'udp.send' section\n");
        return -1;
    }

    const char *ip;

    ip = json_get_string(json_get(send, "dst_ip"), NULL);
    if (ip) {
        strncpy(out->dst_ip, ip, sizeof(out->dst_ip) - 1);
        out->dst_ip[sizeof(out->dst_ip) - 1] = '\0';
    }

    out->dst_port = json_get_int(json_get(send, "dst_port"), 0);
    if (out->dst_port <= 0 || out->dst_port > 65535) {
        fprintf(stderr, "Config: invalid dst_port\n");
        return -1;
    }

    ip = json_get_string(json_get(send, "src_ip"), "0.0.0.0");
    strncpy(out->src_ip, ip, sizeof(out->src_ip) - 1);
    out->src_ip[sizeof(out->src_ip) - 1] = '\0';

    out->src_port = json_get_int(json_get(send, "src_port"), 0);

    const char *payload_file = json_get_string(json_get(send, "payload_file"), NULL);
    if (payload_file) {
        strncpy(out->payload_file, payload_file, sizeof(out->payload_file) - 1);
        out->payload_file[sizeof(out->payload_file) - 1] = '\0';
    }

    out->count = json_get_int(json_get(send, "count"), 1);
    out->interval_ms = json_get_int(json_get(send, "interval_ms"), 0);

    return 0;
}

void config_free(config_t *cfg)
{
    if (!cfg) return;
    if (cfg->root) {
        json_free(cfg->root);
        cfg->root = NULL;
    }
    cfg->loaded = 0;
}

void config_print(const config_t *cfg)
{
    if (!cfg || !cfg->loaded) {
        printf("No configuration loaded\n");
        return;
    }

    printf("Configuration file: %s\n", cfg->filename);
    printf("Valid: %s\n", cfg->loaded ? "yes" : "no");
}
