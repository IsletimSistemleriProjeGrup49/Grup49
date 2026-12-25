/*
 * logger.c
 * ----------------------------------------------------------------------
 * Sorumlu: Suat Yikit (B251208011)
 * Gercek gerceklesim TODO olarak birakilmistir; bkz. logger.h.
 * ----------------------------------------------------------------------
 */

#include "logger.h"
#include "common/utils.h"

#include <string.h>

status_t logger_init(logger_t *logger, const char *log_file_path, bool also_log_to_stdout)
{
    if (logger == NULL) {
        return STATUS_INVALID_ARG;
    }
    memset(logger, 0, sizeof(*logger));
    logger->also_log_to_stdout = also_log_to_stdout;
    (void)log_file_path;

    /* TODO(Suat): pthread_mutex_init(&logger->lock, NULL) yap;
     * log_file_path verilmisse fopen ile dosyayi ac (logger->file). */

    return STATUS_OK;
}

void logger_destroy(logger_t *logger)
{
    (void)logger;

    /* TODO(Suat): dosyayi kapat (varsa), mutex'i yok et. */
}

void logger_log(logger_t *logger, log_level_t level, const char *thread_id, const char *fmt, ...)
{
    (void)logger;
    (void)level;
    (void)thread_id;
    (void)fmt;

    /* TODO(Suat): va_list ile bicimlendir, mutex ile koru, zaman damgasi
     * (current_wall_clock_string) + seviye + thread_id ekleyerek
     * dosyaya/stdout'a yaz. */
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
