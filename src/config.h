/*
 * Configuration file loader
 *
 * Loads JSON configuration and provides access to settings.
 * Configuration file structure:
 * {
 *   "udp": {
 *     "send": {
 *       "src_ip": "0.0.0.0",
 *       "src_port": 0,
 *       "dst_ip": "127.0.0.1",
 *       "dst_port": 8080,
 *       "payload_file": "/path/to/file",
 *       "count": 100,
 *       "interval_ms": 100
 *     }
 *   }
 * }
 */

#ifndef CONFIG_H
#define CONFIG_H

#include "json.h"

typedef struct {
    char src_ip[64];
    int src_port;
    char dst_ip[64];
    int dst_port;
    char payload_file[256];
    int count;
    int interval_ms;
} udp_send_config_t;

typedef struct {
    int loaded;
    char filename[256];
    json_value_t *root;
} config_t;

/*
 * Initialize configuration
 */
int config_init(config_t *cfg, const char *filename);

/*
 * Load configuration from file
 */
int config_load(config_t *cfg, const char *filename);

/*
 * Get UDP send configuration
 * Returns 0 on success, -1 on error
 */
int config_get_udp_send(const config_t *cfg, udp_send_config_t *out);

/*
 * Free configuration
 */
void config_free(config_t *cfg);

/*
 * Print configuration info
 */
void config_print(const config_t *cfg);

#endif /* CONFIG_H */
