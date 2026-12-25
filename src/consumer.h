#ifndef CONSUMER_H
#define CONSUMER_H

/*
 * consumer.h — Tuketici (ve Tuketici-Uretici) Thread Modulu
 * ----------------------------------------------------------------------
 * Sorumlu: Ahmet Aziz Uyar (b241210023)
 * ----------------------------------------------------------------------
 */

#include "common/types.h"

/*
 * consumer_thread_main:
 *   THREAD_ROLE_CONSUMER ve THREAD_ROLE_CONSUMER_PRODUCER rollerinin
 *   ORTAK giris noktasidir (pthread_create imzasina uygun).
 *
 * Parametre:
 *   arg - (thread_context_t *). ctx->input_buffer NULL OLAMAZ.
 *         ctx->config.role == THREAD_ROLE_CONSUMER ise
 *           ctx->output_buffer NULL olmalidir (sadece tuketir).
 *         ctx->config.role == THREAD_ROLE_CONSUMER_PRODUCER ise
 *           ctx->output_buffer de NULL OLAMAZ (tukettigini isleyip baska
 *           tampona ekler; orn. "B>C3>A").
 *
 * Beklenen davranis (TODO olarak birakildi), THREAD_ROLE_CONSUMER icin:
 *   dongu, is_shutdown_requested() true olana kadar:
 *     1) deadlock_mark_waiting(...) cagir
 *     2) t0 = current_time_ms(); buffer_get(ctx->input_buffer, &value) cagir
 *        - STATUS_SHUTDOWN donerse dongunden cik
 *     3) elapsed = current_time_ms() - t0;
 *        stats_record_wait_time(ctx->stats, (double)elapsed) VE
 *        stats_record_block_time(ctx->stats, (double)elapsed) cagir
 *        (bkz. stats.h — ayni olcum, iki farkli raporlama metrigi icin)
 *     4) deadlock_mark_acquired/released, logger_log_consume,
 *        stats_record_consume cagir
 *     5) sleep_ms(ctx->config.interval_ms)  // "hesaplamayi simule etme"
 *
 * THREAD_ROLE_CONSUMER_PRODUCER icin EK adim (4. adimdan sonra):
 *     4.5) value'yu isleyip (orn. donusturup) ctx->output_buffer'a,
 *          AYNI olcum+kayit desenini (t0/elapsed/stats_record_wait_time/
 *          stats_record_block_time) tekrarlayarak buffer_put ile ekle;
 *          bu da logger_log_produce + stats_record_produce ister.
 *
 * ONEMLI TASARIM KARARI — KILIT SIRASI VE DENEY 3 (Kilitlenme):
 *   Bir CONSUMER_PRODUCER thread, tek "transfer" isleminde IKI FARKLI
 *   tampon kilidine (input ve output) ihtiyac duyar. Eger TUM thread'ler
 *   bu kilitleri HER ZAMAN AYNI GLOBAL SIRADA (orn. alfabetik: once 'A'
 *   sonra 'B') alirsa dongusel bekleme (circular wait) OLUSMAZ ve
 *   kilitlenme engellenir.
 *
 *   Deney 3 ("Kilitlenme" senaryosu, bkz. INTERFACES.md ve odev PDF'i
 *   sayfa 4) ise KASITLI OLARAK kilitlenme uretmemizi ister: bazi
 *   thread'ler A'yi once B'yi sonra, bazilari B'yi once A'yi sonra
 *   kilitlemelidir. Bu nedenle kilit alma SIRASI, sabit/alfabetik degil,
 *   config dosyasindaki thread tanimina (baglanti yonune) bagli olarak
 *   DEGISKEN tutulmalidir — gercek kilitlenmeyi uretecek ve
 *   deadlock.c'nin tespit edebilecegi sekilde TODO olarak birakilmistir.
 *
 * Donus: pthread uyumu icin her zaman NULL.
 *
 * TODO(Ahmet): Yukaridaki iki davranisi (CONSUMER ve CONSUMER_PRODUCER)
 * ctx->config.role'e gore dallanarak gerceklestir.
 */
void *consumer_thread_main(void *arg);

#endif /* CONSUMER_H */
