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
 * Davranis, THREAD_ROLE_CONSUMER icin (is_shutdown_requested() true olana
 * kadar tekrarlanir):
 *     1) Girdi kilidi istenir, tampon bossa kosul degiskeninde beklenir;
 *        STATUS_SHUTDOWN donerse donguden cikilir.
 *     2) Gecen sure stats_record_wait_time ve stats_record_block_time ile
 *        kaydedilir (bkz. stats.h - ayni olcum, iki farkli metrik).
 *     3) Kilit eldeyken deger alinir; kilit, tuketim ve izleyici kayitlari
 *        yapilir, sonra kilit birakilir.
 *     4) sleep_ms(ctx->config.interval_ms)  // "hesaplamayi simule etme"
 *
 * THREAD_ROLE_CONSUMER_PRODUCER icin 3. adimda girdi kilidi birakilmadan
 * cikti kilidi de (sinirli sureyle) istenir; deger iki kilit de eldeyken
 * girdiden ciktiya tasinir. Kilit alinamazsa veya cikti doluysa her iki
 * kilit de birakilip kisa bir beklemeden sonra yeniden denenir.
 *
 * ONEMLI TASARIM KARARI — KILIT SIRASI VE DENEY 3 (Kilitlenme):
 *   Tum thread'ler iki kilidi AYNI GLOBAL SIRADA (orn. alfabetik) alsaydi
 *   dongusel bekleme (circular wait) OLUSMAZDI. Deney 3 ise KASITLI olarak
 *   kilitlenme uretmemizi ister (bkz. INTERFACES.md ve odev PDF'i sayfa 4).
 *   Bu nedenle sira sabit degildir: once girdi, sonra cikti kilitlenir;
 *   "A>C3>B" ile "B>C4>A" boylece kilitleri zit sirada alir ve
 *   deadlock.c'nin tespit ettigi gercek kilitlenme olusur.
 *
 * Donus: pthread uyumu icin her zaman NULL.
 */
void *consumer_thread_main(void *arg);

#endif /* CONSUMER_H */
