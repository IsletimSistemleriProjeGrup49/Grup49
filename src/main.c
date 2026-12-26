/*
 * main.c — Program Giris Noktasi ve Modul Entegrasyonu
 * ----------------------------------------------------------------------
 * Sorumlu: Ahmet Aziz Uyar (b241210023) (proje yoneticisi / ana sistem ve entegrasyon)
 *
 * Bu dosya, diger TUM modulleri (config, buffer, producer, consumer,
 * deadlock, logger, stats) SADECE kendi PUBLIC header arayuzleri
 * uzerinden kullanir. Bu, "iskelet" tasariminin amacidir: her modulun
 * gercek govdesi (TODO) tamamlandiginda main.c'nin DEGISMESI GEREKMEZ.
 *
 * Akis:
 *   1) argv[1]'den yapilandirma dosyasi yolu alinir
 *   2) config_load  -> system_config_t
 *   3) logger_init, stats_init, deadlock_monitor_init
 *   4) config.buffer_count kadar bounded_buffer_t -> buffer_init
 *   5) config.thread_count kadar thread_context_t hazirlanir (rol bilgisine
 *      gore input/output buffer isaretcileri kurulur)
 *   6) Her thread_context_t icin pthread_create (role'e gore
 *      producer_thread_main veya consumer_thread_main)
 *   7) Ayri bir deadlock izleyici thread'i baslatilir
 *   8) main thread, config.runtime_seconds kadar bekler (SIGINT de erken
 *      sonlandirabilir)
 *   9) request_shutdown() + tum tamponlarda buffer_shutdown_wake_all()
 *  10) pthread_join (tum uretici/tuketici thread'leri + izleyici thread'i)
 *  11) stats_print_report
 *  12) Tum kaynaklar serbest birakilir (buffer_destroy, *_destroy)
 * ----------------------------------------------------------------------
 */

#include "common/types.h"
#include "common/utils.h"
#include "config.h"
#include "buffer.h"
#include "producer.h"
#include "consumer.h"
#include "deadlock.h"
#include "logger.h"
#include "stats.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* SIGINT (Ctrl+C) yakalayici: kullanici erken sonlandirmak isterse,
 * runtime_seconds dolmasini beklemeden GUVENLI sonlandirma baslatilir.
 * Sinyal isleyici icinde SADECE async-signal-safe bir islem (bayrak
 * set etme) yapilir; bu yuzden dogrudan request_shutdown() cagrilabilir
 * (sig_atomic_t yazimi guvenlidir). */
static void handle_sigint(int signum)
{
    (void)signum;
    request_shutdown();
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Kullanim: %s <yapilandirma_dosyasi>\n", argv[0]);
        fprintf(stderr, "Ornek:    %s configs/sample.txt\n", argv[0]);
        return EXIT_FAILURE;
    }

    const char *config_path = argv[1];

    /* --- 1) Yapilandirmayi yukle --- */
    system_config_t config;
    memset(&config, 0, sizeof(config));

    status_t status = config_load(config_path, &config);
    if (status != STATUS_OK) {
        fprintf(stderr, "HATA: Yapilandirma yuklenemedi (kod=%d): %s\n",
                (int)status, config_path);
        return EXIT_FAILURE;
    }

    /* --- 2) Sinyal isleyici --- */
    signal(SIGINT, handle_sigint);

    /* --- 3) Paylasilan alt sistemleri hazirla --- */
    logger_t logger;
    if (logger_init(&logger, "run.log", true) != STATUS_OK) {
        fprintf(stderr, "HATA: Logger ilklendirilemedi.\n");
        return EXIT_FAILURE;
    }

    stats_t stats;
    if (stats_init(&stats) != STATUS_OK) {
        fprintf(stderr, "HATA: Istatistik modulu ilklendirilemedi.\n");
        logger_destroy(&logger);
        return EXIT_FAILURE;
    }

    deadlock_monitor_t monitor;
    if (deadlock_monitor_init(&monitor) != STATUS_OK) {
        fprintf(stderr, "HATA: Deadlock izleyici ilklendirilemedi.\n");
        stats_destroy(&stats);
        logger_destroy(&logger);
        return EXIT_FAILURE;
    }

    /* --- 4) Paylasilan tamponlari olustur --- */
    bounded_buffer_t buffers[MAX_BUFFERS];
    int buffers_ready = 0;
    for (int i = 0; i < config.buffer_count; i++) {
        if (buffer_init(&buffers[i], config.buffers[i].name,
                         config.buffers[i].capacity) != STATUS_OK) {
            fprintf(stderr, "HATA: '%c' tamponu ilklendirilemedi.\n",
                    config.buffers[i].name);
            /* Simdiye kadar basariyla olusturulan (0..buffers_ready-1)
             * tamponlari serbest birakip (kaynak sizintisi olmadan) cik. */
            for (int j = 0; j < buffers_ready; j++) {
                buffer_destroy(&buffers[j]);
            }
            deadlock_monitor_destroy(&monitor);
            stats_destroy(&stats);
            logger_destroy(&logger);
            return EXIT_FAILURE;
        }
        buffers_ready++;
    }

    /* --- 5) Thread baglamlarini (context) hazirla --- */
    thread_context_t contexts[MAX_THREADS];
    volatile sig_atomic_t *shutdown_flag = get_shutdown_flag_ptr();

    for (int i = 0; i < config.thread_count; i++) {
        thread_context_t *ctx = &contexts[i];
        memset(ctx, 0, sizeof(*ctx));

        ctx->config = config.threads[i];
        ctx->logger = &logger;
        ctx->stats = &stats;
        ctx->deadlock_monitor = &monitor;
        ctx->shutdown_flag = shutdown_flag;

        if (ctx->config.input_buffer_name != '\0') {
            int idx = config_find_buffer_index(&config, ctx->config.input_buffer_name);
            ctx->input_buffer = (idx >= 0) ? &buffers[idx] : NULL;
        }
        if (ctx->config.output_buffer_name != '\0') {
            int idx = config_find_buffer_index(&config, ctx->config.output_buffer_name);
            ctx->output_buffer = (idx >= 0) ? &buffers[idx] : NULL;
        }
    }

    /* --- 6) Uretici/tuketici thread'lerini baslat --- */
    for (int i = 0; i < config.thread_count; i++) {
        thread_context_t *ctx = &contexts[i];
        void *(*entry_point)(void *) =
            (ctx->config.role == THREAD_ROLE_PRODUCER)
                ? producer_thread_main
                : consumer_thread_main; /* CONSUMER ve CONSUMER_PRODUCER
                                           ayni giris noktasini paylasir */

        if (pthread_create(&ctx->handle, NULL, entry_point, ctx) != 0) {
            fprintf(stderr, "HATA: '%s' thread'i olusturulamadi.\n", ctx->config.id);

            /* Simdiye kadar baslatilan (0..i-1) thread'leri AYNI guvenli
             * sonlandirma mekanizmasiyla (bkz. common/utils.h) durdurup
             * join et, sonra tum kaynaklari serbest birak. */
            request_shutdown();
            for (int b = 0; b < config.buffer_count; b++) {
                buffer_shutdown_wake_all(&buffers[b]);
            }
            for (int j = 0; j < i; j++) {
                pthread_join(contexts[j].handle, NULL);
            }
            for (int b = 0; b < config.buffer_count; b++) {
                buffer_destroy(&buffers[b]);
            }
            deadlock_monitor_destroy(&monitor);
            stats_destroy(&stats);
            logger_destroy(&logger);
            return EXIT_FAILURE;
        }
    }

    /* --- 7) Deadlock izleyici thread'ini baslat --- */
    deadlock_monitor_args_t monitor_args = {
        .monitor = &monitor,
        .logger = &logger,
        .stats = &stats,
        .check_interval_ms = 500,
        .shutdown_flag = shutdown_flag
    };
    pthread_t monitor_thread;
    if (pthread_create(&monitor_thread, NULL, deadlock_monitor_thread_main, &monitor_args) != 0) {
        fprintf(stderr, "HATA: Deadlock izleyici thread'i olusturulamadi.\n");

        /* TUM uretici/tuketici thread'leri zaten baslatilmisti; ayni
         * guvenli sonlandirma mekanizmasiyla durdurup kaynaklari birak. */
        request_shutdown();
        for (int b = 0; b < config.buffer_count; b++) {
            buffer_shutdown_wake_all(&buffers[b]);
        }
        for (int j = 0; j < config.thread_count; j++) {
            pthread_join(contexts[j].handle, NULL);
        }
        for (int b = 0; b < config.buffer_count; b++) {
            buffer_destroy(&buffers[b]);
        }
        deadlock_monitor_destroy(&monitor);
        stats_destroy(&stats);
        logger_destroy(&logger);
        return EXIT_FAILURE;
    }

    /* --- 8) Yapilandirilan sure kadar calistir --- */
    logger_log(&logger, LOG_LEVEL_INFO, "SYSTEM",
               "Sistem baslatildi. %d thread, %d tampon, %d sn calisacak.",
               config.thread_count, config.buffer_count, config.runtime_seconds);

    for (int waited = 0; waited < config.runtime_seconds && !is_shutdown_requested(); waited++) {
        sleep_ms(1000);
    }

    /* --- 9) Guvenli sonlandirmayi baslat --- */
    request_shutdown();
    for (int i = 0; i < config.buffer_count; i++) {
        buffer_shutdown_wake_all(&buffers[i]);
    }

    /* --- 10) Tum thread'lerin bitmesini bekle --- */
    for (int i = 0; i < config.thread_count; i++) {
        pthread_join(contexts[i].handle, NULL);
    }
    pthread_join(monitor_thread, NULL);

    logger_log(&logger, LOG_LEVEL_INFO, "SYSTEM", "Sistem sonlandirildi.");

    /* --- 11) Performans raporunu yazdir --- */
    stats_print_report(&stats, stdout);

    /* --- 12) Kaynaklari serbest birak --- */
    for (int i = 0; i < config.buffer_count; i++) {
        buffer_destroy(&buffers[i]);
    }
    deadlock_monitor_destroy(&monitor);
    stats_destroy(&stats);
    logger_destroy(&logger);

    return EXIT_SUCCESS;
}
