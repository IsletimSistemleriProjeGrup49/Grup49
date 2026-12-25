#ifndef COMMON_UTILS_H
#define COMMON_UTILS_H

/*
 * common/utils.h
 * ----------------------------------------------------------------------
 * Tum modullerin kullanabilecegi, PROJEYE OZGU olmayan (uretici/tuketici
 * mantigi ICERMEYEN) genel yardimci fonksiyonlar.
 *
 * Bu dosyadaki fonksiyonlar TAMAMEN gerceklenmistir (TODO degildir);
 * cunku bunlar herhangi bir ekip uyesinin "asil gorevi" degil, ortak
 * altyapidir. Lutfen imzalarini DEGISTIRMEDEN kullanin.
 * ----------------------------------------------------------------------
 */

#include <signal.h>   /* sig_atomic_t icin */
#include <stdbool.h>
#include <stddef.h>

/* ------------------------------------------------------------------ */
/* Zaman yardimcilari                                                   */
/* ------------------------------------------------------------------ */

/*
 * current_time_ms:
 *   Monotonik saatten (CLOCK_MONOTONIC) milisaniye cinsinden bir zaman
 *   damgasi dondurur. Takvim saati DEGILDIR; sadece IKI CAGRI ARASINDAKI
 *   FARKI olcmek icin kullanilmalidir (orn. bekleme suresi, throughput).
 *
 * Donus: milisaniye cinsinden, programin baslangicina gore artan bir sayac.
 *
 * Kullanim kurali: TUM proje icinde sure olcumu bu fonksiyon ile yapilir;
 * gettimeofday() veya time() ile karistirilmaz (birim tutarliligi icin).
 */
long current_time_ms(void);

/*
 * current_wall_clock_string:
 *   Log satirlarinda kullanilmak uzere "SS:DD:ss.mmm" (HH:MM:SS.mmm)
 *   biciminde, takvim saatine dayali okunabilir bir zaman damgasi uretir.
 *
 * Parametreler:
 *   out_buffer     - sonucun yazilacagi tampon (cagiran ayirir)
 *   out_buffer_len - out_buffer boyutu (en az 16 byte onerilir)
 *
 * Donus: yok. out_buffer her zaman NUL-sonlandirilmis olarak doldurulur.
 */
void current_wall_clock_string(char *out_buffer, size_t out_buffer_len);

/*
 * sleep_ms:
 *   Cagiran thread'i yaklasik 'milliseconds' kadar uyutur (nanosleep
 *   tabanli). Odev metninde belirtilen "her is parcaciginin zamanlamasi
 *   sleep() metodu ile gerceklestirilir" kuralinin POSIX karsiligidir.
 *
 * Parametreler:
 *   milliseconds - 0 veya pozitif bekleme suresi (milisaniye). Negatif
 *                  deger verilirse fonksiyon hicbir sey yapmadan doner.
 */
void sleep_ms(int milliseconds);

/* ------------------------------------------------------------------ */
/* Metin yardimcilari (config.c tarafindan kullanilmasi beklenir)       */
/* ------------------------------------------------------------------ */

/*
 * trim_whitespace:
 *   Verilen NUL-sonlandirilmis string'in basindaki ve sonundaki bosluk
 *   karakterlerini (space, tab, \r, \n) YERINDE (in-place) temizler.
 *
 * Parametreler:
 *   line - degistirilecek string (NULL olamaz, NUL-sonlandirilmis olmali)
 */
void trim_whitespace(char *line);

/*
 * is_blank_or_comment_line:
 *   Satirin yapilandirma ayristiricisi tarafindan YOK SAYILMASI gereken
 *   bir satir olup olmadigini belirler: bos satir veya "//" ya da "#"
 *   ile baslayan yorum satiri.
 *
 * Donus: true ise config.c bu satiri atlamalidir.
 */
bool is_blank_or_comment_line(const char *line);

/* ------------------------------------------------------------------ */
/* Guvenli sonlandirma (graceful shutdown) bayragi                      */
/* ------------------------------------------------------------------ */
/*
 * GUVENLI SONLANDIRMA KURALI (tum ekip icin baglayicidir):
 *   1) main(), config.runtime_seconds kadar bekledikten SONRA (veya
 *      SIGINT alindiginda) request_shutdown() cagirir.
 *   2) Bundan sonra buffer.c icindeki buffer_put()/buffer_get() gibi
 *      bloke OLABILEN tum fonksiyonlar, bekleme donguusunde PERIYODIK
 *      olarak is_shutdown_requested() kontrol etmeli; true donerse
 *      STATUS_SHUTDOWN ile hemen geri donmelidir (sonsuza kadar
 *      beklememelidir).
 *   3) producer_thread_main()/consumer_thread_main(), STATUS_SHUTDOWN
 *      gordugunde donguusunu sonlandirip normal sekilde return etmelidir
 *      (pthread_cancel KULLANILMAZ; thread'ler kendi istegiyle cikar).
 *   4) main(), tum kosul degiskenlerini (pthread_cond_broadcast) bu
 *      bayrak set edildikten hemen sonra UYANDIRMALIDIR ki bloke
 *      thread'ler kurali kontrol edebilsin (bkz. buffer_shutdown_wake_all,
 *      buffer.h).
 */

/* request_shutdown: global sonlandirma bayragini set eder (thread-safe). */
void request_shutdown(void);

/* is_shutdown_requested: bayragin guncel degerini okur (thread-safe). */
bool is_shutdown_requested(void);

/* get_shutdown_flag_ptr: thread_context_t.shutdown_flag alanina atanacak
 * ham isaretciyi dondurur (main.c tarafindan kullanilir). */
volatile sig_atomic_t *get_shutdown_flag_ptr(void);

#endif /* COMMON_UTILS_H */
