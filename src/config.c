/*
 * config.c — Yapilandirma dosyasi ayristiricisi.
 * Sorumlu: Muhammed Aziz Kul (B251208026)
 */

#include "config.h"
#include "common/utils.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char id[MAX_THREAD_ID_LEN];
    int interval_ms;
} pending_interval_t;

/* Bir sayisal alani tasma ve artakalan karakter denetimiyle okur. */
static bool parse_integer(const char *text, int *value)
{
    char *end = NULL;
    long parsed;

    if (text == NULL || *text == '\0' || value == NULL) {
        return false;
    }

    errno = 0;
    parsed = strtol(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0' ||
        parsed < INT_MIN || parsed > INT_MAX) {
        return false;
    }

    *value = (int)parsed;
    return true;
}

/* Thread kimlikleri P veya C ile baslar ve devaminda rakam tasir. */
static bool valid_thread_id(const char *id)
{
    size_t length;

    if (id == NULL) {
        return false;
    }
    length = strlen(id);
    if (length < 2 || length >= MAX_THREAD_ID_LEN ||
        (id[0] != 'P' && id[0] != 'C')) {
        return false;
    }
    for (size_t i = 1; i < length; i++) {
        if (!isdigit((unsigned char)id[i])) {
            return false;
        }
    }
    return true;
}

static bool valid_buffer_name(const char *name)
{
    return name != NULL && name[0] >= 'A' && name[0] <= 'Z' && name[1] == '\0';
}

static int find_thread_index(const system_config_t *config, const char *id)
{
    for (int i = 0; i < config->thread_count; i++) {
        if (strcmp(config->threads[i].id, id) == 0) {
            return i;
        }
    }
    return -1;
}

/* Config satirlarindaki satir sonu yorumlarini, ayiraclarin disinda keser. */
static void strip_inline_comment(char *line)
{
    for (char *cursor = line; *cursor != '\0'; cursor++) {
        if (*cursor == '#' || (cursor[0] == '/' && cursor[1] == '/')) {
            *cursor = '\0';
            break;
        }
    }
}

static status_t parse_buffer_line(char *line, system_config_t *config)
{
    char *open = strchr(line, '[');
    char *close = strchr(line, ']');
    int capacity;

    if (open == NULL || close == NULL || close[1] != '\0' ||
        open != line + 1 || strchr(open + 1, '[') != NULL ||
        strchr(close + 1, ']') != NULL) {
        return STATUS_PARSE_ERROR;
    }
    if (line[0] < 'A' || line[0] > 'Z') {
        return STATUS_PARSE_ERROR;
    }
    *close = '\0';
    if (!parse_integer(open + 1, &capacity)) {
        return STATUS_PARSE_ERROR;
    }
    if (capacity < 1 || config->buffer_count >= MAX_BUFFERS ||
        config_find_buffer_index(config, line[0]) >= 0) {
        return STATUS_VALIDATION_ERROR;
    }

    config->buffers[config->buffer_count].name = line[0];
    config->buffers[config->buffer_count].capacity = capacity;
    config->buffer_count++;
    return STATUS_OK;
}

static status_t parse_route_line(char *line, system_config_t *config)
{
    char *parts[3] = { NULL, NULL, NULL };
    int part_count = 1;
    char *cursor;
    thread_config_t thread = { 0 };

    parts[0] = line;
    for (cursor = line; *cursor != '\0'; cursor++) {
        if (*cursor == '>') {
            if (part_count >= 3) {
                return STATUS_PARSE_ERROR;
            }
            *cursor = '\0';
            parts[part_count++] = cursor + 1;
        }
    }
    if (part_count < 2) {
        return STATUS_PARSE_ERROR;
    }
    for (int i = 0; i < part_count; i++) {
        trim_whitespace(parts[i]);
        if (parts[i][0] == '\0') {
            return STATUS_PARSE_ERROR;
        }
    }

    if (part_count == 3) {
        if (!valid_buffer_name(parts[0]) || !valid_thread_id(parts[1]) ||
            parts[1][0] != 'C' || !valid_buffer_name(parts[2])) {
            return STATUS_PARSE_ERROR;
        }
        if (config_find_buffer_index(config, parts[0][0]) < 0 ||
            config_find_buffer_index(config, parts[2][0]) < 0) {
            return STATUS_VALIDATION_ERROR;
        }
        thread.role = THREAD_ROLE_CONSUMER_PRODUCER;
        thread.input_buffer_name = parts[0][0];
        thread.output_buffer_name = parts[2][0];
        memcpy(thread.id, parts[1], strlen(parts[1]) + 1);
    } else if (valid_buffer_name(parts[0])) {
        if (!valid_thread_id(parts[1]) || parts[1][0] != 'C') {
            return STATUS_PARSE_ERROR;
        }
        if (config_find_buffer_index(config, parts[0][0]) < 0) {
            return STATUS_VALIDATION_ERROR;
        }
        thread.role = THREAD_ROLE_CONSUMER;
        thread.input_buffer_name = parts[0][0];
        memcpy(thread.id, parts[1], strlen(parts[1]) + 1);
    } else {
        if (!valid_thread_id(parts[0]) || parts[0][0] != 'P' ||
            !valid_buffer_name(parts[1])) {
            return STATUS_PARSE_ERROR;
        }
        if (config_find_buffer_index(config, parts[1][0]) < 0) {
            return STATUS_VALIDATION_ERROR;
        }
        thread.role = THREAD_ROLE_PRODUCER;
        thread.output_buffer_name = parts[1][0];
        memcpy(thread.id, parts[0], strlen(parts[0]) + 1);
    }

    if (find_thread_index(config, thread.id) >= 0 ||
        config->thread_count >= MAX_THREADS) {
        return STATUS_VALIDATION_ERROR;
    }
    config->threads[config->thread_count++] = thread;
    return STATUS_OK;
}

status_t config_load(const char *path, system_config_t *out_config)
{
    FILE *file;
    char line[MAX_CONFIG_LINE_LEN];
    pending_interval_t intervals[MAX_THREADS];
    int interval_count = 0;
    bool runtime_seen = false;
    status_t result = STATUS_OK;

    if (out_config == NULL) {
        return STATUS_INVALID_ARG;
    }
    memset(out_config, 0, sizeof(*out_config));
    if (path == NULL) {
        return STATUS_INVALID_ARG;
    }

    file = fopen(path, "r");
    if (file == NULL) {
        return STATUS_IO_ERROR;
    }

    while (fgets(line, sizeof(line), file) != NULL) {
        size_t length;
        char *colon;
        int value;

        length = strlen(line);
        if (length > 0 && line[length - 1] != '\n') {
            int ch = fgetc(file);
            if (ch != EOF && ch != '\n') {
                while (ch != '\n' && ch != EOF) {
                    /* Uzun satirin kalanini atarak sonraki satiri koru. */
                    ch = fgetc(file);
                }
                result = STATUS_PARSE_ERROR;
                break;
            }
        }

        trim_whitespace(line);
        if (is_blank_or_comment_line(line)) {
            continue;
        }
        strip_inline_comment(line);
        trim_whitespace(line);
        if (line[0] == '\0') {
            continue;
        }

        if (strchr(line, '[') != NULL || strchr(line, ']') != NULL) {
            result = parse_buffer_line(line, out_config);
        } else if (line[0] == 't' && line[1] == ':') {
            if (runtime_seen || !parse_integer(line + 2, &value)) {
                result = runtime_seen ? STATUS_VALIDATION_ERROR : STATUS_PARSE_ERROR;
            } else if (value < 1) {
                result = STATUS_VALIDATION_ERROR;
            } else {
                out_config->runtime_seconds = value;
                runtime_seen = true;
            }
        } else if (strchr(line, '>') != NULL) {
            result = parse_route_line(line, out_config);
        } else if ((colon = strchr(line, ':')) != NULL) {
            if (strchr(colon + 1, ':') != NULL) {
                result = STATUS_PARSE_ERROR;
            } else {
                *colon = '\0';
                trim_whitespace(line);
                trim_whitespace(colon + 1);
                if (!valid_thread_id(line) || !parse_integer(colon + 1, &value)) {
                    result = STATUS_PARSE_ERROR;
                } else if (value < 1 || interval_count >= MAX_THREADS) {
                    result = STATUS_VALIDATION_ERROR;
                } else {
                    for (int i = 0; i < interval_count; i++) {
                        if (strcmp(intervals[i].id, line) == 0) {
                            result = STATUS_VALIDATION_ERROR;
                            break;
                        }
                    }
                    if (result == STATUS_OK) {
                        memcpy(intervals[interval_count].id, line, strlen(line) + 1);
                        intervals[interval_count].interval_ms = value;
                        interval_count++;
                    }
                }
            }
        } else {
            result = STATUS_PARSE_ERROR;
        }

        if (result != STATUS_OK) {
            break;
        }
    }

    if (ferror(file)) {
        result = STATUS_IO_ERROR;
    }
    fclose(file);
    if (result != STATUS_OK) {
        return result;
    }

    for (int i = 0; i < interval_count; i++) {
        int thread_index = find_thread_index(out_config, intervals[i].id);
        if (thread_index < 0) {
            return STATUS_VALIDATION_ERROR;
        }
        out_config->threads[thread_index].interval_ms = intervals[i].interval_ms;
    }

    return config_validate(out_config);
}

status_t config_validate(const system_config_t *config)
{
    if (config == NULL || config->buffer_count < 1 ||
        config->buffer_count > MAX_BUFFERS || config->thread_count < 3 ||
        config->thread_count > MAX_THREADS || config->runtime_seconds < 1) {
        return STATUS_VALIDATION_ERROR;
    }

    for (int i = 0; i < config->buffer_count; i++) {
        if (config->buffers[i].name < 'A' || config->buffers[i].name > 'Z' ||
            config->buffers[i].capacity < 1) {
            return STATUS_VALIDATION_ERROR;
        }
        for (int j = i + 1; j < config->buffer_count; j++) {
            if (config->buffers[i].name == config->buffers[j].name) {
                return STATUS_VALIDATION_ERROR;
            }
        }
    }

    for (int i = 0; i < config->thread_count; i++) {
        const thread_config_t *thread = &config->threads[i];

        if (!valid_thread_id(thread->id) || thread->interval_ms < 1) {
            return STATUS_VALIDATION_ERROR;
        }
        for (int j = i + 1; j < config->thread_count; j++) {
            if (strcmp(thread->id, config->threads[j].id) == 0) {
                return STATUS_VALIDATION_ERROR;
            }
        }

        switch (thread->role) {
        case THREAD_ROLE_PRODUCER:
            if (thread->id[0] != 'P' || thread->input_buffer_name != '\0' ||
                thread->output_buffer_name == '\0' ||
                config_find_buffer_index(config, thread->output_buffer_name) < 0) {
                return STATUS_VALIDATION_ERROR;
            }
            break;
        case THREAD_ROLE_CONSUMER:
            if (thread->id[0] != 'C' || thread->input_buffer_name == '\0' ||
                thread->output_buffer_name != '\0' ||
                config_find_buffer_index(config, thread->input_buffer_name) < 0) {
                return STATUS_VALIDATION_ERROR;
            }
            break;
        case THREAD_ROLE_CONSUMER_PRODUCER:
            if (thread->id[0] != 'C' || thread->input_buffer_name == '\0' ||
                thread->output_buffer_name == '\0' ||
                config_find_buffer_index(config, thread->input_buffer_name) < 0 ||
                config_find_buffer_index(config, thread->output_buffer_name) < 0) {
                return STATUS_VALIDATION_ERROR;
            }
            break;
        default:
            return STATUS_VALIDATION_ERROR;
        }
    }

    return STATUS_OK;
}

void config_print(const system_config_t *config, FILE *out)
{
    if (config == NULL || out == NULL) {
        return;
    }

    fprintf(out, "Calisma suresi: %d saniye\n", config->runtime_seconds);
    fprintf(out, "Tamponlar (%d):\n", config->buffer_count);
    for (int i = 0; i < config->buffer_count; i++) {
        fprintf(out, "  %c[%d]\n", config->buffers[i].name,
                config->buffers[i].capacity);
    }
    fprintf(out, "Thread'ler (%d):\n", config->thread_count);
    for (int i = 0; i < config->thread_count; i++) {
        const thread_config_t *thread = &config->threads[i];
        const char *role = thread->role == THREAD_ROLE_PRODUCER ? "uretici" :
                           thread->role == THREAD_ROLE_CONSUMER ? "tuketici" :
                           "tuketici-uretici";
        fprintf(out, "  %s (%s): giris=%c, cikis=%c, aralik=%d ms\n",
                thread->id, role,
                thread->input_buffer_name == '\0' ? '-' : thread->input_buffer_name,
                thread->output_buffer_name == '\0' ? '-' : thread->output_buffer_name,
                thread->interval_ms);
    }
}

int config_find_buffer_index(const system_config_t *config, char buffer_name)
{
    if (config == NULL || config->buffer_count < 0 ||
        config->buffer_count > MAX_BUFFERS) {
        return -1;
    }

    for (int i = 0; i < config->buffer_count; i++) {
        if (config->buffers[i].name == buffer_name) {
            return i;
        }
    }

    return -1;
}
