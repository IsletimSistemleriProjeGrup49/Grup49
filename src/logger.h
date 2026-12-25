#ifndef LOGGER_H
#define LOGGER_H

/*
 * logger.h — Thread-Safe Loglama Modulu
 * ----------------------------------------------------------------------
 * Sorumlu: Suat Yikit (B251208011)
 *
 * Odev geregi EN AZ su olaylar loglanmalidir (bkz. odev PDF'i Bolum 2.b):
 *   - Ureticilerin oge uretmesi
 *   - Tuketicilerin oge tuketmesi
 *   - Senkronizasyon olaylari (orn. "Thread P1, R1 kilidini aldi/birakti")
 *   - Kilitlenmeler (deadlock)
 *
 * Bu modul, producer.c/consumer.c/deadlock.c gibi BIRDEN FAZLA thread
 * tarafindan ESZAMANLI cagrilacagindan bastan sona THREAD-SAFE
 * olmalidir (dahili mutex ile serilestirilmis yazma).
 * ----------------------------------------------------------------------
 */

#include "common/types.h"
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>

typedef enum {
    LOG_LEVEL_INFO,
    LOG_LEVEL_WARN,
    LOG_LEVEL_ERROR,
    LOG_LEVEL_DEADLOCK
} log_level_t;

/* struct logger: common/types.h'de "logger_t" olarak ileri bildirilmistir. */
struct logger {
    FILE *file;                  /* log dosyasi (NULL ise sadece stdout'a yazilir) */
    bool also_log_to_stdout;
    pthread_mutex_t lock;        /* file/stdout'a yazmayi serilestirir */
};

/*
 * logger_init:
 *   Logger'i hazirlar. log_file_path NULL/bos ise sadece stdout kullanilir.
 *
 * Parametreler:
 *   logger              - ilklendirilecek yapi (NULL olamaz)
 *   log_file_path       - log dosyasinin yolu, ya da NULL
 *   also_log_to_stdout  - true ise dosyaya yazarken AYNI ZAMANDA stdout'a
 *                         da yazilir (deney sirasinda terminalden izlemek
 *                         icin onerilir; odev teslim ciktisi da budur)
 *
 * Donus: STATUS_OK / STATUS_IO_ERROR (dosya acilamazsa) /
 *        STATUS_INVALID_ARG (logger == NULL)
 */
status_t logger_init(logger_t *logger, const char *log_file_path, bool also_log_to_stdout);

/* logger_destroy: dosyayi kapatir, mutex'i yok eder. */
void logger_destroy(logger_t *logger);

/*
 * logger_log:
 *   Genel amacli, printf tarzi bicimlendirilmis log satiri yazar.
 *   Cikti bicimi SERBESTTIR (Suat ozellestirebilir) ancak SUNLARI
 *   ICERMELIDIR: zaman damgasi (bkz. common/utils.h
 *   current_wall_clock_string), seviye (level) ve thread_id.
 *
 * Parametreler:
 *   logger    - hedef logger (NULL olamaz)
 *   level     - log seviyesi
 *   thread_id - olayin ait oldugu thread kimligi, orn. "P1"; genel/sistem
 *               mesajlari icin "SYSTEM" kullanilabilir
 *   fmt, ...  - printf bicim dizesi ve degiskenleri
 */
void logger_log(logger_t *logger, log_level_t level, const char *thread_id, const char *fmt, ...);

/*
 * Asagidaki ozel amacli fonksiyonlar, odev PDF'inin zorunlu kildigi
 * olay turleri icin HAZIR ARAYUZLERDIR; producer.c/consumer.c/deadlock.c
 * bu fonksiyonlari cagirir (logger_log'u dogrudan cagirmak yerine), boyle
 * ki log bicimi TEK BIR YERDEN (logger.c) tutarli sekilde degistirilebilsin.
 */

/* Bir uretici 'value' degerini 'buffer_name' tamponuna EKLEDIGINDE. */
void logger_log_produce(logger_t *logger, const char *thread_id, char buffer_name, int value);

/* Bir tuketici 'buffer_name' tamponundan 'value' degerini ALDIGINDA. */
void logger_log_consume(logger_t *logger, const char *thread_id, char buffer_name, int value);

/* Bir thread 'resource_name' kaynaginin kilidini ALDIGINDA
 * (orn. "Thread P1, A kilidini aldi"). */
void logger_log_lock_acquire(logger_t *logger, const char *thread_id, char resource_name);

/* Bir thread 'resource_name' kaynaginin kilidini BIRAKTIGINDA. */
void logger_log_lock_release(logger_t *logger, const char *thread_id, char resource_name);

/* Kilitlenme (deadlock) tespit edildiginde; 'detail' orn. tespit edilen
 * dongudeki thread/kaynak zincirinin okunabilir aciklamasi olmalidir. */
void logger_log_deadlock(logger_t *logger, const char *detail);

#endif /* LOGGER_H */
