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
 * Beklenen davranis (TODO olarak birakildi):
 *   dongu, is_shutdown_requested() true olana kadar:
 *     1) rastgele/sirali bir tamsayi uret
 *     2) deadlock_mark_waiting(ctx->deadlock_monitor, ctx->config.id,
 *        ctx->output_buffer->name) cagir
 *     3) t0 = current_time_ms(); buffer_put(ctx->output_buffer, value) cagir
 *        - STATUS_SHUTDOWN donerse dongunden cik
 *     4) elapsed = current_time_ms() - t0;
 *        stats_record_wait_time(ctx->stats, (double)elapsed) VE
 *        stats_record_block_time(ctx->stats, (double)elapsed) cagir
 *        (bkz. stats.h — ikisi de AYNI olcumden beslenir, farkli metrikler
 *        icin kullanilir: ilki ortalama, ikincisi kumulatif/toplam)
 *     5) deadlock_mark_acquired(...) / deadlock_mark_released(...) cagir
 *     6) logger_log_produce(ctx->logger, ctx->config.id,
 *        ctx->output_buffer->name, value) cagir
 *     7) stats_record_produce(ctx->stats) cagir
 *     8) sleep_ms(ctx->config.interval_ms) ile bekle
 *
 * NOT: 3-4. adimlardaki zaman olcumu TUM uretici/tuketici cagri
 * noktalarinda AYNI sekilde yapilmalidir (bkz. INTERFACES.md §5 "Cagri
 * Sirasi Kurali" — tek, tutarli bir olcum noktasi).
 *
 * Donus: pthread uyumu icin her zaman NULL doner (cikis bilgisi, stats
 * uzerinden paylasilan sayaclara yazilarak raporlanir, donus degeri
 * ile DEGIL).
 *
 * TODO(Ahmet): Yukaridaki donguyu gerceklestir.
 */
void *producer_thread_main(void *arg);

#endif /* PRODUCER_H */
