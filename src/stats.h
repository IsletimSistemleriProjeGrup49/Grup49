#ifndef STATS_H
#define STATS_H

/*
 * stats.h — Performans Istatistikleri Modulu
 * ----------------------------------------------------------------------
 * Sorumlu: Suat Yikit (B251208011)
 *
 * Odev PDF'i Bolum 2.c'de istenen metrikleri toplar:
 *   - Verim (throughput)
 *   - Ortalama bekleme sureleri
 *   - Is parcacigi bloke olma sureleri
 *   - Kilitlenme sikligi
 *   - CPU kullanimi (istege bagli)
 *
 * Bu modul BIRDEN FAZLA thread tarafindan ESZAMANLI guncellenecek tek
 * bir PAYLASILAN sayac kumesi tutar; bu yuzden tum stats_record_* /
 * stats_get_* fonksiyonlari THREAD-SAFE olmalidir (dahili mutex).
 * ----------------------------------------------------------------------
 */

#include "common/types.h"
#include <stdio.h>

/* struct stats: common/types.h'de "stats_t" olarak ileri bildirilmistir. */
struct stats {
    pthread_mutex_t lock;

    long total_produced;     /* tum ureticilerin urettigi toplam oge */
    long total_consumed;     /* tum tuketicilerin tukettigi toplam oge */

    double total_wait_time_ms;   /* bloke/bekleme surelerinin toplami (ms) */
    long wait_samples;            /* kac olcum ornegi toplandigi (ortalama icin) */

    double total_block_time_ms;  /* TUM thread'lerin bloke kaldigi KUMULATIF toplam sure */
    long block_samples;           /* kac bloke olma olayi oldugu (istege bagli ek kirilim icin; zorunlu degil) */

    long deadlock_count;          /* tespit edilen kilitlenme sayisi */

    long start_time_ms;           /* current_time_ms() ile program baslangici */
};

/*
 * stats_init:
 *   Tum sayaclari sifirlar, mutex'i ilklendirir, start_time_ms'i
 *   current_time_ms() ile damgalar (throughput hesaplamak icin referans).
 *
 * Donus: STATUS_OK / STATUS_ERROR / STATUS_INVALID_ARG (stats == NULL).
 */
status_t stats_init(stats_t *stats);

/* stats_destroy: mutex'i yok eder. */
void stats_destroy(stats_t *stats);

/* stats_record_produce / stats_record_consume:
 *   Ilgili sayaclari ATOMIK (mutex korumali) olarak bir artirir. */
void stats_record_produce(stats_t *stats);
void stats_record_consume(stats_t *stats);

/*
 * stats_record_wait_time VE stats_record_block_time — ORTAK OLCUM KURALI:
 *
 *   Her iki fonksiyon da AYNI tek olcum noktasindan beslenir: uretici/
 *   tuketici tarafi, buffer_put()/buffer_get() cagrisinin HEMEN ONCESI
 *   ve HEMEN SONRASI arasindaki farki current_time_ms() ile olcer
 *   (bkz. INTERFACES.md §5 "Cagri Sirasi Kurali"). Bu TEK olcum degeri,
 *   HER IKI fonksiyona da BIRLIKTE gecirilir:
 *
 *     long t0 = current_time_ms();
 *     status_t rc = buffer_put(buf, value);   // veya buffer_get(...)
 *     double elapsed_ms = (double)(current_time_ms() - t0);
 *     stats_record_wait_time(stats, elapsed_ms);
 *     stats_record_block_time(stats, elapsed_ms);
 *
 *   Odev PDF'inin istedigi IKI AYRI metrik, bu TEK olcumun FARKLI
 *   bicimde AGGREGATE edilmesiyle elde edilir:
 *     - stats_record_wait_time -> "Ortalama bekleme sureleri" metrigi
 *       icin ORTALAMA alinir (bkz. stats_get_avg_wait_time_ms:
 *       total_wait_time_ms / wait_samples).
 *     - stats_record_block_time -> "Is parcacigi bloke olma sureleri"
 *       metrigi icin TOPLAM/KUMULATIF deger olarak tutulur
 *       (total_block_time_ms; sistemin tum calisma suresi boyunca TUM
 *       thread'lerin toplam ne kadar bloke kaldigini gosterir).
 *
 *   Bu tasarim, buffer.c'nin logger/stats modullerinden BAGIMSIZ
 *   kalmasini korur (olcum buffer.c ICINDE degil, onu CAGIRAN
 *   producer.c/consumer.c tarafinda yapilir).
 */

/* wait_ms - olculen sure (>= 0); bkz. yukaridaki ortak olcum kurali. */
void stats_record_wait_time(stats_t *stats, double wait_ms);

/* block_ms - olculen sure (>= 0); bkz. yukaridaki ortak olcum kurali. */
void stats_record_block_time(stats_t *stats, double block_ms);

/* stats_record_deadlock: her kilitlenme tespitinde deadlock.c tarafindan
 * cagrilir; deadlock_count'u bir artirir. */
void stats_record_deadlock(stats_t *stats);

/*
 * stats_get_throughput:
 *   Saniye basina tuketilen oge sayisini dondurur:
 *     throughput = total_consumed / gecen_sure_saniye
 *
 * Donus: >= 0.0 (henuz zaman gecmediyse 0.0 dondurulmelidir, 0'a bolme
 *        YAPILMAMALIDIR).
 */
double stats_get_throughput(stats_t *stats);

/* stats_get_avg_wait_time_ms: total_wait_time_ms / wait_samples
 * (wait_samples == 0 ise 0.0 doner). */
double stats_get_avg_wait_time_ms(stats_t *stats);

/*
 * stats_print_report:
 *   Tum metrikleri okunabilir bicimde 'out' akisina (orn. stdout veya bir
 *   sonuc dosyasi) yazdirir. Odev raporundaki "Performans Degerlendirmesi"
 *   bolumu ICIN kullanilacak ham veriyi uretir.
 */
void stats_print_report(stats_t *stats, FILE *out);

#endif /* STATS_H */
