/*
 * consumer.c
 * ----------------------------------------------------------------------
 * Sorumlu: Ahmet Aziz Uyar (b241210023)
 * Tuketici (ve tuketici-uretici) thread dongusu; bkz. consumer.h.
 * ----------------------------------------------------------------------
 */

#include "consumer.h"
#include "buffer.h"
#include "deadlock.h"
#include "logger.h"
#include "stats.h"
#include "common/utils.h"

#include <stdbool.h>

/*
 * CP_OUTPUT_LOCK_TIMEOUT_MS:
 *   THREAD_ROLE_CONSUMER_PRODUCER rolundeki bir thread, cikti tamponunun
 *   kilidini (girdi tamponunu ZATEN tutarken) EN FAZLA bu kadar sure
 *   bekler. Bilerek, main.c'deki deadlock izleyici kontrol araligindan
 *   (500 ms) DAHA UZUN secilmistir: boylece olasi bir AB-BA kilitlenmesi,
 *   kendiliginden zaman asimiyla cozulmeden ONCE en az bir kez
 *   deadlock_check_cycle() tarafindan GOZLEMLENIP kullaniciya
 *   raporlanabilir (bkz. INTERFACES.md §10, deadlock.h). Zaman asimi,
 *   programin kalici olarak kilitli kalip "teslim edilebilir bicimde
 *   sonlanamamasini" ENGELLER; gercek tespit gorevi bagimsiz izleyici
 *   thread'ine aittir.
 */
#define CP_OUTPUT_LOCK_TIMEOUT_MS 2000

/* Tampon bos/dolu oldugunda veya kilit alinamadiginda, tekrar denemeden
 * once beklenen kisa geri cekilme (backoff) suresi (ms). */
#define CP_RETRY_BACKOFF_MS 5

/* --------------------------------------------------------------------
 * run_plain_consumer: THREAD_ROLE_CONSUMER icin basit tuketim donguusu.
 * -------------------------------------------------------------------- */
static void run_plain_consumer(thread_context_t *ctx)
{
    while (!is_shutdown_requested()) {
        bounded_buffer_t *in = ctx->input_buffer;
        int value = 0;

        deadlock_mark_waiting(ctx->deadlock_monitor, ctx->config.id, in->name);

        long t0 = current_time_ms();
        buffer_lock(in);
        status_t rc = buffer_wait_not_empty_locked(in);
        double elapsed_ms = (double)(current_time_ms() - t0);

        stats_record_wait_time(ctx->stats, elapsed_ms);
        stats_record_block_time(ctx->stats, elapsed_ms);

        if (rc != STATUS_OK) {
            buffer_unlock(in);
            break;
        }

        /* Kayitlar kilit GERCEKTEN eldeyken yapilir (bkz. producer.c). */
        deadlock_mark_acquired(ctx->deadlock_monitor, ctx->config.id, in->name);
        logger_log_lock_acquire(ctx->logger, ctx->config.id, in->name);

        buffer_try_remove_locked(in, &value);
        logger_log_consume(ctx->logger, ctx->config.id, in->name, value);
        stats_record_consume(ctx->stats);

        logger_log_lock_release(ctx->logger, ctx->config.id, in->name);
        deadlock_mark_released(ctx->deadlock_monitor, ctx->config.id, in->name);
        buffer_unlock(in);

        /* "Hesaplamayi simule etme": tuketilen veriyi isliyormus gibi bekle. */
        sleep_ms(ctx->config.interval_ms);
    }
}

/*
 * transfer_one_item:
 *   THREAD_ROLE_CONSUMER_PRODUCER thread'inin TEK bir "tuket -> ilet"
 *   transfer islemini gerceklestirir. Kilitler HER ZAMAN once girdi,
 *   sonra cikti tamponu sirasiyla alinir (bkz. consumer.h "ONEMLI
 *   TASARIM KARARI"). Farkli baglanti yonune sahip thread'ler (orn.
 *   "A>C3>B" girdi=A/cikti=B iken "B>C4>A" girdi=B/cikti=A olunca) bu
 *   AYNI kural uygulandiginda birbirine GORE ZIT fiziksel kilit sirasi
 *   olusturur — bu, Deney 3/5'in kasitli kilitlenme senaryosu icin
 *   gereken mekanizmadir.
 *
 * Deger, IKI kilit de eldeyken ve ciktida yer oldugu gorulunce tasinir;
 * boylece basarisiz bir denemede geri koyma gerekmez, FIFO sirasi bozulmaz.
 *
 * Donus: STATUS_OK (bir oge tasindi) veya STATUS_SHUTDOWN.
 */
static status_t transfer_one_item(thread_context_t *ctx)
{
    bounded_buffer_t *in = ctx->input_buffer;
    bounded_buffer_t *out = ctx->output_buffer;

    while (!is_shutdown_requested()) {
        /* --- 1) Girdi tamponunun kilidini al --- */
        deadlock_mark_waiting(ctx->deadlock_monitor, ctx->config.id, in->name);
        buffer_lock(in);
        deadlock_mark_acquired(ctx->deadlock_monitor, ctx->config.id, in->name);

        if (buffer_is_empty_locked(in)) {
            /* Girdi bos: bu bir "gercek" kilit olayi olarak LOGLANMAZ
             * (sadece yoklama); deadlock defteri yine de guncel tutulur.
             * Kisa sureligine geri cekilip tekrar denenir. */
            deadlock_mark_released(ctx->deadlock_monitor, ctx->config.id, in->name);
            buffer_unlock(in);
            sleep_ms(CP_RETRY_BACKOFF_MS);
            continue;
        }

        logger_log_lock_acquire(ctx->logger, ctx->config.id, in->name);

        /* --- 2) Girdi kilidi hala elimizdeyken, cikti kilidini SINIRLI
         * SUREDE almayi dene (kasitli zit-sira kilitlenme senaryosu) --- */
        deadlock_mark_waiting(ctx->deadlock_monitor, ctx->config.id, out->name);
        status_t lock_result = buffer_timed_lock(out, CP_OUTPUT_LOCK_TIMEOUT_MS);

        if (lock_result != STATUS_OK) {
            /* Cikti kilidi zaman asimina ugradi (olasi kilitlenme): girdi
             * kilidini birakip geri cekil. GERCEK kilitlenme TESPITI ve
             * raporlamasi bagimsiz izleyici thread'inin isidir
             * (deadlock_check_cycle + logger_log_deadlock). */
            /* Bekleme kaydini temizlemek icin: hala girdiyi elimizde
             * tuttugumuzu yeniden belirtiyoruz (bkz. deadlock.c
             * deadlock_mark_acquired). */
            deadlock_mark_acquired(ctx->deadlock_monitor, ctx->config.id, in->name);
            logger_log_lock_release(ctx->logger, ctx->config.id, in->name);
            deadlock_mark_released(ctx->deadlock_monitor, ctx->config.id, in->name);
            buffer_unlock(in);
            sleep_ms(CP_RETRY_BACKOFF_MS);
            continue;
        }

        deadlock_mark_acquired(ctx->deadlock_monitor, ctx->config.id, out->name);
        logger_log_lock_acquire(ctx->logger, ctx->config.id, out->name);

        /* --- 3) Iki kilit de elimizde: ciktida yer varsa tasi --- */
        bool delivered = !buffer_is_full_locked(out);
        if (delivered) {
            /* "Isleme": bu projede tukettigi veriyi OLDUGU GIBI baska bir
             * tampona iletir (zincirleme uretici-tuketici mekanizmasini
             * gostermek amaclanir; odev PDF'i spesifik bir sayisal donusum
             * algoritmasi istemez). Gercek "hesaplama" suresi, dongunun
             * sonundaki sleep_ms(interval_ms) ile simule edilir. */
            int value = 0;
            buffer_try_remove_locked(in, &value);
            logger_log_consume(ctx->logger, ctx->config.id, in->name, value);
            stats_record_consume(ctx->stats);

            buffer_try_insert_locked(out, value);
            logger_log_produce(ctx->logger, ctx->config.id, out->name, value);
            stats_record_produce(ctx->stats);
        }

        logger_log_lock_release(ctx->logger, ctx->config.id, out->name);
        deadlock_mark_released(ctx->deadlock_monitor, ctx->config.id, out->name);
        buffer_unlock(out);

        logger_log_lock_release(ctx->logger, ctx->config.id, in->name);
        deadlock_mark_released(ctx->deadlock_monitor, ctx->config.id, in->name);
        buffer_unlock(in);

        if (delivered) {
            return STATUS_OK;
        }
        sleep_ms(CP_RETRY_BACKOFF_MS);
    }

    return STATUS_SHUTDOWN;
}

/* --------------------------------------------------------------------
 * run_consumer_producer: THREAD_ROLE_CONSUMER_PRODUCER icin dongusu.
 * -------------------------------------------------------------------- */
static void run_consumer_producer(thread_context_t *ctx)
{
    while (!is_shutdown_requested()) {
        /* Bekleme suresi, tekrar denemeler DAHIL tek transferin uctan uca
         * suresidir (bkz. INTERFACES.md §5). Transfer tamamlanamadan
         * sonlandirma gelse BILE kaydedilir; aksi halde kilitlenmede
         * gecen sure bloke olma metriginde gorunmezdi. */
        long t0 = current_time_ms();
        status_t rc = transfer_one_item(ctx);
        double elapsed_ms = (double)(current_time_ms() - t0);
        stats_record_wait_time(ctx->stats, elapsed_ms);
        stats_record_block_time(ctx->stats, elapsed_ms);

        if (rc != STATUS_OK) {
            break;
        }

        sleep_ms(ctx->config.interval_ms);
    }
}

void *consumer_thread_main(void *arg)
{
    thread_context_t *ctx = (thread_context_t *)arg;
    if (ctx == NULL || ctx->input_buffer == NULL) {
        return NULL;
    }

    if (ctx->config.role == THREAD_ROLE_CONSUMER_PRODUCER && ctx->output_buffer != NULL) {
        run_consumer_producer(ctx);
    } else {
        run_plain_consumer(ctx);
    }

    return NULL;
}
