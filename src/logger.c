/*
 * logger.c
 * ----------------------------------------------------------------------
 * Sorumlu: Suat Yikit (B251208011)
 * Thread-safe loglama modulu; bkz. logger.h.
 * ----------------------------------------------------------------------
 */

#include "logger.h"
#include "common/utils.h"

#include <string.h>

static const char *level_to_string(log_level_t level)
{
    switch (level) {
        case LOG_LEVEL_INFO:     return "INFO";
        case LOG_LEVEL_WARN:     return "WARN";
        case LOG_LEVEL_ERROR:    return "ERROR";
        case LOG_LEVEL_DEADLOCK: return "DEADLOCK";
        default:                 return "INFO";
    }
}

status_t logger_init(logger_t *logger, const char *log_file_path, bool also_log_to_stdout)
{
    if (logger == NULL) {
        return STATUS_INVALID_ARG;
    }

    memset(logger, 0, sizeof(*logger));
    logger->also_log_to_stdout = also_log_to_stdout;

    if (pthread_mutex_init(&logger->lock, NULL) != 0) {
        return STATUS_ERROR;
    }

    if (log_file_path != NULL && log_file_path[0] != '\0') {
        logger->file = fopen(log_file_path, "w");
        if (logger->file == NULL) {
            pthread_mutex_destroy(&logger->lock);
            return STATUS_IO_ERROR;
        }
    }

    return STATUS_OK;
}

void logger_destroy(logger_t *logger)
{
    if (logger == NULL) {
        return;
    }

    pthread_mutex_lock(&logger->lock);
    if (logger->file != NULL) {
        fflush(logger->file);
        fclose(logger->file);
        logger->file = NULL;
    }
    pthread_mutex_unlock(&logger->lock);

    pthread_mutex_destroy(&logger->lock);
}

void logger_log(logger_t *logger, log_level_t level, const char *thread_id, const char *fmt, ...)
{
    if (logger == NULL || fmt == NULL) {
        return;
    }

    char ts[32];
    current_wall_clock_string(ts, sizeof(ts));

    const char *id = (thread_id != NULL && thread_id[0] != '\0') ? thread_id : "SYSTEM";
    const char *lvl = level_to_string(level);

    char msg[1024];
    va_list args;
    va_start(args, fmt);
    vsnprintf(msg, sizeof(msg), fmt, args);
    va_end(args);

    pthread_mutex_lock(&logger->lock);

    if (logger->file != NULL) {
        fprintf(logger->file, "[%s] [%s] [%s] %s\n", ts, lvl, id, msg);
        fflush(logger->file);
    }

    if (logger->also_log_to_stdout || logger->file == NULL) {
        fprintf(stdout, "[%s] [%s] [%s] %s\n", ts, lvl, id, msg);
        fflush(stdout);
    }

    pthread_mutex_unlock(&logger->lock);
}

void logger_log_produce(logger_t *logger, const char *thread_id, char buffer_name, int value)
{
    logger_log(logger, LOG_LEVEL_INFO, thread_id,
               "uretti -> tampon=%c deger=%d", buffer_name, value);
}

void logger_log_consume(logger_t *logger, const char *thread_id, char buffer_name, int value)
{
    logger_log(logger, LOG_LEVEL_INFO, thread_id,
               "tuketti -> tampon=%c deger=%d", buffer_name, value);
}

void logger_log_lock_acquire(logger_t *logger, const char *thread_id, char resource_name)
{
    logger_log(logger, LOG_LEVEL_INFO, thread_id,
               "%c kilidini aldi", resource_name);
}

void logger_log_lock_release(logger_t *logger, const char *thread_id, char resource_name)
{
    logger_log(logger, LOG_LEVEL_INFO, thread_id,
               "%c kilidini birakti", resource_name);
}

void logger_log_deadlock(logger_t *logger, const char *detail)
{
    logger_log(logger, LOG_LEVEL_DEADLOCK, "SYSTEM", "KILITLENME TESPIT EDILDI: %s",
               detail != NULL ? detail : "(detay yok)");
}
