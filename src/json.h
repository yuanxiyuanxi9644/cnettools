/*
 * Lightweight JSON parser for configuration files
 *
 * Supports:
 *   - Objects { ... }
 *   - Arrays [ ... ]
 *   - Strings (double-quoted)
 *   - Numbers (integers and floats)
 *   - Booleans (true/false)
 *   - Null
 *   - Nested structures
 *
 * Limitation: Whitespace handling is basic, no escape sequence processing
 */

#ifndef JSON_H
#define JSON_H

#include <stdio.h>

typedef enum {
    JSON_NULL,
    JSON_BOOL,
    JSON_NUMBER,
    JSON_STRING,
    JSON_ARRAY,
    JSON_OBJECT
} json_type_t;

typedef struct json_value json_value_t;

typedef struct {
    int count;
    char **keys;
    json_value_t **values;
} json_object_t;

typedef struct {
    int count;
    json_value_t **elements;
} json_array_t;

struct json_value {
    json_type_t type;
    union {
        int bool_val;
        double number_val;
        char *string_val;
        json_array_t *array_val;
        json_object_t *object_val;
    } u;
};

/* Parse JSON from file */
json_value_t *json_parse_file(FILE *fp);

/* Parse JSON from string */
json_value_t *json_parse_string(const char *str);

/* Free JSON value */
void json_free(json_value_t *v);

/* Get value by key (for objects) */
json_value_t *json_get(const json_value_t *obj, const char *key);

/* Get element by index (for arrays) */
json_value_t *json_get_at(const json_value_t *arr, int index);

/* Get integer value */
int json_get_int(const json_value_t *v, int default_val);

/* Get double value */
double json_get_double(const json_value_t *v, double default_val);

/* Get string value (caller must copy if needed) */
const char *json_get_string(const json_value_t *v, const char *default_val);

/* Get boolean value */
int json_get_bool(const json_value_t *v, int default_val);

/* Get array count */
int json_get_count(const json_value_t *arr);

/* Print JSON value (debug) */
void json_print(const json_value_t *v, int indent);

#endif /* JSON_H */
