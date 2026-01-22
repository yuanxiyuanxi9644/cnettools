/*
 * Lightweight JSON parser implementation
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "json.h"

static void *json_malloc(size_t size)
{
    void *p = malloc(size);
    if (!p) {
        fprintf(stderr, "JSON: memory allocation failed\n");
        exit(1);
    }
    return p;
}

static void json_skip_whitespace(const char **p)
{
    while (**p && isspace(**p)) (*p)++;
}

static json_value_t *json_new_value(void)
{
    json_value_t *v = json_malloc(sizeof(json_value_t));
    v->type = JSON_NULL;
    return v;
}

static int json_parse_value(const char **p, json_value_t *v);
static int json_parse_string_value(const char **p, json_value_t *v);
static int json_parse_object(const char **p, json_value_t *v);
static int json_parse_array(const char **p, json_value_t *v);
static int json_parse_number(const char **p, json_value_t *v);

static json_value_t *json_parse(const char **p)
{
    json_skip_whitespace(p);
    if (!**p) return NULL;

    json_value_t *v = json_new_value();
    if (json_parse_value(p, v)) {
        return v;
    }
    json_free(v);
    return NULL;
}

static int json_parse_value(const char **p, json_value_t *v)
{
    json_skip_whitespace(p);
    char c = **p;

    if (c == '{') {
        return json_parse_object(p, v);
    } else if (c == '[') {
        return json_parse_array(p, v);
    } else if (c == '"') {
        return json_parse_string_value(p, v);
    } else if (isdigit(c) || c == '-') {
        return json_parse_number(p, v);
    } else if (strncmp(*p, "true", 4) == 0) {
        (*p) += 4;
        v->type = JSON_BOOL;
        v->u.bool_val = 1;
        return 1;
    } else if (strncmp(*p, "false", 5) == 0) {
        (*p) += 5;
        v->type = JSON_BOOL;
        v->u.bool_val = 0;
        return 1;
    } else if (strncmp(*p, "null", 4) == 0) {
        (*p) += 4;
        v->type = JSON_NULL;
        return 1;
    }

    return 0;
}

static int json_parse_object(const char **p, json_value_t *v)
{
    if (**p != '{') return 0;
    (*p)++;

    json_object_t *obj = json_malloc(sizeof(json_object_t));
    obj->count = 0;
    obj->keys = NULL;
    obj->values = NULL;

    json_skip_whitespace(p);

    if (**p == '}') {
        (*p)++;
        v->type = JSON_OBJECT;
        v->u.object_val = obj;
        return 1;
    }

    while (**p) {
        json_skip_whitespace(p);
        if (**p != '"') break;

        json_value_t key_value;
        if (!json_parse_string_value(p, &key_value)) {
            free(obj->keys);
            free(obj->values);
            free(obj);
            return 0;
        }
        char *key = key_value.u.string_val;

        json_skip_whitespace(p);
        if (**p != ':') {
            free(key);
            free(obj->keys);
            free(obj->values);
            free(obj);
            return 0;
        }
        (*p)++;

        json_value_t *value = json_parse(p);
        if (!value) {
            free(key);
            free(obj->keys);
            free(obj->values);
            free(obj);
            return 0;
        }

        /* Expand arrays */
        void *tmp = realloc(obj->keys, (obj->count + 1) * sizeof(char *));
        if (!tmp) { free(key); free(obj->keys); free(obj->values); free(obj); json_free(value); return 0; }
        obj->keys = tmp;

        tmp = realloc(obj->values, (obj->count + 1) * sizeof(json_value_t *));
        if (!tmp) { free(key); free(obj->keys); free(obj->values); free(obj); json_free(value); return 0; }
        obj->values = tmp;

        obj->keys[obj->count] = key;
        obj->values[obj->count] = value;
        obj->count++;

        json_skip_whitespace(p);
        if (**p == '}') {
            (*p)++;
            v->type = JSON_OBJECT;
            v->u.object_val = obj;
            return 1;
        }
        if (**p != ',') break;
        (*p)++;
    }

    free(obj->keys);
    free(obj->values);
    free(obj);
    return 0;
}

static int json_parse_array(const char **p, json_value_t *v)
{
    if (**p != '[') return 0;
    (*p)++;

    json_array_t *arr = json_malloc(sizeof(json_array_t));
    arr->count = 0;
    arr->elements = NULL;

    json_skip_whitespace(p);

    if (**p == ']') {
        (*p)++;
        v->type = JSON_ARRAY;
        v->u.array_val = arr;
        return 1;
    }

    while (**p) {
        json_value_t *value = json_parse(p);
        if (!value) {
            free(arr->elements);
            free(arr);
            return 0;
        }

        void *tmp = realloc(arr->elements, (arr->count + 1) * sizeof(json_value_t *));
        if (!tmp) { free(arr->elements); free(arr); json_free(value); return 0; }
        arr->elements = tmp;
        arr->elements[arr->count] = value;
        arr->count++;

        json_skip_whitespace(p);
        if (**p == ']') {
            (*p)++;
            v->type = JSON_ARRAY;
            v->u.array_val = arr;
            return 1;
        }
        if (**p != ',') break;
        (*p)++;
    }

    free(arr->elements);
    free(arr);
    return 0;
}

static int json_parse_string_value(const char **p, json_value_t *v)
{
    if (**p != '"') return 0;
    (*p)++;

    const char *start = *p;
    size_t len = 0;

    while (**p && **p != '"') {
        if (**p == '\\' && (*p)[1]) {
            (*p) += 2;
            len += 2;
        } else {
            (*p)++;
            len++;
        }
    }

    if (**p != '"') return 0;
    (*p)++;

    char *str = json_malloc(len + 1);
    memcpy(str, start, len);
    str[len] = '\0';

    v->type = JSON_STRING;
    v->u.string_val = str;
    return 1;
}

static int json_parse_number(const char **p, json_value_t *v)
{
    const char *start = *p;
    char *end;

    strtod(start, &end);
    if (end == start) return 0;

    v->type = JSON_NUMBER;
    v->u.number_val = strtod(start, &end);
    *p = end;
    return 1;
}

/* Public API implementation */

json_value_t *json_parse_file(FILE *fp)
{
    if (!fp) return NULL;

    /* Read entire file into buffer */
    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    char *buf = json_malloc(size + 1);
    size_t n = fread(buf, 1, size, fp);
    buf[n] = '\0';

    const char *p = buf;
    json_value_t *v = json_parse(&p);

    free(buf);
    return v;
}

json_value_t *json_parse_string(const char *str)
{
    if (!str) return NULL;
    const char *p = str;
    return json_parse(&p);
}

void json_free(json_value_t *v)
{
    if (!v) return;

    switch (v->type) {
        case JSON_STRING:
            free(v->u.string_val);
            break;
        case JSON_ARRAY:
            if (v->u.array_val) {
                for (int i = 0; i < v->u.array_val->count; i++) {
                    json_free(v->u.array_val->elements[i]);
                }
                free(v->u.array_val->elements);
                free(v->u.array_val);
            }
            break;
        case JSON_OBJECT:
            if (v->u.object_val) {
                for (int i = 0; i < v->u.object_val->count; i++) {
                    free(v->u.object_val->keys[i]);
                    json_free(v->u.object_val->values[i]);
                }
                free(v->u.object_val->keys);
                free(v->u.object_val->values);
                free(v->u.object_val);
            }
            break;
        default:
            break;
    }
    free(v);
}

json_value_t *json_get(const json_value_t *obj, const char *key)
{
    if (!obj || obj->type != JSON_OBJECT || !key || !obj->u.object_val) return NULL;

    for (int i = 0; i < obj->u.object_val->count; i++) {
        if (strcmp(obj->u.object_val->keys[i], key) == 0) {
            return obj->u.object_val->values[i];
        }
    }
    return NULL;
}

json_value_t *json_get_at(const json_value_t *arr, int index)
{
    if (!arr || arr->type != JSON_ARRAY || index < 0 || !arr->u.array_val) return NULL;
    if (index >= arr->u.array_val->count) return NULL;
    return arr->u.array_val->elements[index];
}

int json_get_int(const json_value_t *v, int default_val)
{
    if (!v || v->type != JSON_NUMBER) return default_val;
    return (int)v->u.number_val;
}

double json_get_double(const json_value_t *v, double default_val)
{
    if (!v || v->type != JSON_NUMBER) return default_val;
    return v->u.number_val;
}

const char *json_get_string(const json_value_t *v, const char *default_val)
{
    if (!v || v->type != JSON_STRING) return default_val;
    return v->u.string_val;
}

int json_get_bool(const json_value_t *v, int default_val)
{
    if (!v || v->type != JSON_BOOL) return default_val;
    return v->u.bool_val;
}

int json_get_count(const json_value_t *arr)
{
    if (!arr || arr->type != JSON_ARRAY || !arr->u.array_val) return -1;
    return arr->u.array_val->count;
}

void json_print(const json_value_t *v, int indent)
{
    if (!v) { printf("null\n"); return; }

    switch (v->type) {
        case JSON_NULL:
            printf("null\n");
            break;
        case JSON_BOOL:
            printf("%s\n", v->u.bool_val ? "true" : "false");
            break;
        case JSON_NUMBER:
            printf("%g\n", v->u.number_val);
            break;
        case JSON_STRING:
            printf("\"%s\"\n", v->u.string_val);
            break;
        case JSON_ARRAY:
            printf("[\n");
            for (int i = 0; i < v->u.array_val->count; i++) {
                printf("%*s", indent + 2, "");
                json_print(v->u.array_val->elements[i], indent + 2);
            }
            printf("%*s]\n", indent, "");
            break;
        case JSON_OBJECT:
            printf("{\n");
            for (int i = 0; i < v->u.object_val->count; i++) {
                printf("%*s\"%s\": ", indent + 2, "", v->u.object_val->keys[i]);
                json_print(v->u.object_val->values[i], indent + 2);
            }
            printf("%*s}\n", indent, "");
            break;
    }
}
