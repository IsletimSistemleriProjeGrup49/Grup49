#ifndef PRODUCER_H
#define PRODUCER_H

/*
 * producer.h — Uretici Thread Modulu
 * ----------------------------------------------------------------------
 * Sorumlu: Ahmet Aziz Uyar (b241210023)
 *
 * THREAD_ROLE_PRODUCER rolundeki her thread icin main.c, bu moduldeki
 * producer_thread_main fonksiyonunu pthread_create'e gecirir.
 * ----------------------------------------------------------------------
 */

#include "common/types.h"

/*
 * producer_thread_main:
 *   Bir uretici thread'inin GIRIS NOKTASIDIR (pthread_create imzasina
 *   uygun: void *(*)(void *)).
 *
 * Parametre:
 *   arg - main.c tarafindan hazirlanmis bir (thread_context_t *) isaretci.
 *         ctx->config.role == THREAD_ROLE_PRODUCER olmalidir.
 *         ctx->output_buffer NULL OLAMAZ (ureticinin yazacagi tampon).
 *         ctx->input_buffer bu rol icin kullanilmaz (NULL beklenir).
 *
 * Davranis (is_shutdown_requested() true olana kadar tekrarlanir):
 *     1) Rastgele bir tamsayi uretilir.
 *     2) deadlock_mark_waiting cagrilir, cikti kilidi istenir; tampon
 *        doluysa kosul degiskeninde beklenir (STATUS_SHUTDOWN donerse
 *        donguden cikilir).
 *     3) Gecen sure stats_record_wait_time ve stats_record_block_time ile
 *        kaydedilir (ayni olcum: ilki ortalama, ikincisi kumulatif).
 *     4) Kilit eldeyken deger eklenir; kilit, uretim ve izleyici kayitlari
 *        yapilir, sonra kilit birakilir.
 *     5) sleep_ms(ctx->config.interval_ms) ile beklenir.
 *
 * Donus: pthread uyumu icin her zaman NULL doner (cikis bilgisi, stats
 * uzerinden paylasilan sayaclara yazilarak raporlanir, donus degeri
 * ile DEGIL).
 */
void *producer_thread_main(void *arg);

#endif /* PRODUCER_H */
