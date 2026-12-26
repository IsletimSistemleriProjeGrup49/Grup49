/*
 * producer.c
 * ----------------------------------------------------------------------
 * Sorumlu: Ahmet Aziz Uyar (b241210023)
 * Uretici thread dongusu; bkz. producer.h.
 * ----------------------------------------------------------------------
 */

#include "producer.h"
#include "buffer.h"
#include "deadlock.h"
#include "logger.h"
#include "stats.h"
#include "common/utils.h"

/*
 * next_random:
 *   Basit bir xorshift32 sozde rastgele sayi ureteci. rand()/rand_r()
 *   KULLANILMAZ: rand() tum programda PAYLASILAN, thread-safe OLMAYAN
 *   global durum tutar; rand_r() ise standart POSIX'te bulunmasina
 *   ragmen taban kutuphaneye bagli olarak her ortamda garanti degildir.
 *   Bunun yerine her uretici thread'i KENDI yerel 'state'ini tasir
 *   (asagida 'seed' degiskeni); boylece ek bir kilide veya platforma
 *   ozgu bir fonksiyona ihtiyac duyulmadan thread-safe rastgelelik
 *   saglanir. Kriptografik kalite GEREKMEZ; sadece dagitik tamsayilar
 *   uretmek yeterlidir.
 *
 * ONKOSUL: '*state' hicbir zaman 0 olmamalidir (xorshift32, 0 tohumuyla
 * sonsuza kadar 0 uretir); cagiran bunu garanti eder.
 */
static unsigned int next_random(unsigned int *state)
{
    unsigned int x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

void *producer_thread_main(void *arg)
{
    thread_context_t *ctx = (thread_context_t *)arg;
    if (ctx == NULL || ctx->output_buffer == NULL) {
        return NULL;
    }

    /* Thread'e OZEL rastgelelik durumu: baslangic zamani + thread
     * kimliginin karmasindan turetilir (ayni anda baslayan thread'lerin
     * farkli diziler uretmesi icin). */
    unsigned int seed = (unsigned int)current_time_ms();
    for (const char *p = ctx->config.id; *p != '\0'; p++) {
        seed = seed * 31u + (unsigned int)(unsigned char)*p;
    }
    if (seed == 0) {
        seed = 1;
    }

    while (!is_shutdown_requested()) {
        int value = (int)(next_random(&seed) % 1000);

        bounded_buffer_t *out = ctx->output_buffer;

        deadlock_mark_waiting(ctx->deadlock_monitor, ctx->config.id, out->name);

        long t0 = current_time_ms();
        buffer_lock(out);
        status_t rc = buffer_wait_not_full_locked(out);
        double elapsed_ms = (double)(current_time_ms() - t0);

        /* Ayni olcum, iki farkli raporlama metrigi icin kullanilir
         * (bkz. stats.h ve INTERFACES.md §5). */
        stats_record_wait_time(ctx->stats, elapsed_ms);
        stats_record_block_time(ctx->stats, elapsed_ms);

        if (rc != STATUS_OK) {
            /* Program sonlandirma asamasinda; deger EKLENMEDI, donguyu
             * guvenli sekilde sonlandir (pthread_cancel KULLANILMAZ). */
            buffer_unlock(out);
            break;
        }

        /* Kilit ile ilgili TUM kayitlar kilit GERCEKTEN eldeyken yapilir.
         * Kilit birakildiktan sonra yapilsaydi, kilidi o anda tutan baska
         * thread'in izleyicideki sahiplik kaydini ezip gercek bir
         * kilitlenmenin gozden kacmasina yol acabilirdi. */
        deadlock_mark_acquired(ctx->deadlock_monitor, ctx->config.id, out->name);
        logger_log_lock_acquire(ctx->logger, ctx->config.id, out->name);

        buffer_try_insert_locked(out, value);
        logger_log_produce(ctx->logger, ctx->config.id, out->name, value);
        stats_record_produce(ctx->stats);

        logger_log_lock_release(ctx->logger, ctx->config.id, out->name);
        deadlock_mark_released(ctx->deadlock_monitor, ctx->config.id, out->name);
        buffer_unlock(out);

        sleep_ms(ctx->config.interval_ms);
    }

    return NULL;
}
