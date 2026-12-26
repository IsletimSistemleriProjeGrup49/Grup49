#ifndef DEADLOCK_H
#define DEADLOCK_H

/*
 * deadlock.h — Kilitlenme (Deadlock) Tespit ve Izleme Modulu
 * ----------------------------------------------------------------------
 * Sorumlu: Ahmet Aziz Uyar (b241210023)
 *
 * Bu modul, thread'lerin hangi kaynaklari (tamponlari) BEKLEDIGINI ve
 * hangilerini ELINDE TUTTUGUNU izleyerek bir "Bekleme Grafigi" (Wait-for
 * Graph) olusturur ve bu grafikte DONGU (cycle) arayarak kilitlenmeyi
 * tespit eder (odev PDF'i Bolum 1.d).
 *
 * NASIL CALISIR (genel akis):
 *   1) producer.c/consumer.c, buffer_put/get cagirmadan HEMEN ONCE
 *      deadlock_mark_waiting() cagirir ("ben su kaynagi bekliyorum").
 *   2) buffer_put/get dondugunde (basariyla kilidi/kaynagi aldiginda)
 *      deadlock_mark_acquired() cagrilir ("artik bu kaynagi elimde
 *      tutuyorum, beklemiyorum").
 *   3) Kritik bolgeden cikinca deadlock_mark_released() cagrilir
 *      ("kaynagi biraktim").
 *   4) Ayri bir izleyici thread'i (deadlock_monitor_thread_main),
 *      periyodik olarak deadlock_check_cycle() cagirarak grafikte
 *      dongu arar; bulursa logger_log_deadlock() ve
 *      stats_record_deadlock() ile raporlar.
 *
 * Bu modul buffer.c'den TAMAMEN BAGIMSIZDIR (buffer.h'i include etmez);
 * sadece thread kimligi (string) ve kaynak kimligi (char) bilir.
 * ----------------------------------------------------------------------
 */

#include "common/types.h"
#include "logger.h"
#include "stats.h"
#include <stdbool.h>
#include <stdio.h>

/*
 * struct deadlock_monitor: common/types.h'de "deadlock_monitor_t" olarak
 * ileri bildirimi yapilmistir.
 *
 * IC TEMSIL (Bekleme Grafigi / Wait-for Graph):
 *   Her bounded_buffer_t'in TEK bir mutex'i oldugundan (her kaynagin EN
 *   FAZLA bir SAHIBI olabilir) ve her thread, tek bir anda EN FAZLA bir
 *   kaynagi BEKLEYEBILECEGINDEN (buffer_put/get veya CONSUMER_PRODUCER
 *   transferi sirali calisir), grafik basit bir "fonksiyonel grafik"
 *   olarak modellenmistir:
 *     waiting_resource[t] = thread t'nin su an bekledigi kaynagin indeksi
 *                           (beklemiyor ise -1)
 *     resource_holder[r]  = kaynak r'yi su an elinde tutan thread'in
 *                           indeksi (bos ise -1)
 *   Thread/kaynak kimlikleri (string/char), ILK deadlock_mark_waiting/
 *   acquired/released cagrisinda OTOMATIK olarak kaydedilir (kayit
 *   icin ayri bir "register" fonksiyonu yoktur).
 *
 *   Dongu tespiti (deadlock_check_cycle), bu modelde: bir thread'den
 *   baslayip waiting_resource -> resource_holder zincirini takip ederek
 *   AYNI thread'e tekrar ulasilip ulasilamadigina bakar (DFS/patika
 *   izleme). Bu, odev PDF'inin istedigi Bekleme Grafigi yaklasimidir.
 */
struct deadlock_monitor {
    pthread_mutex_t lock;     /* asagidaki tum alanlari korur */
    int thread_count;
    int resource_count;

    char thread_ids[MAX_THREADS][MAX_THREAD_ID_LEN];
    int waiting_resource[MAX_THREADS];   /* -1 = beklemiyor */

    char resource_names[MAX_BUFFERS];
    int resource_holder[MAX_BUFFERS];     /* -1 = kimse tutmuyor */
};

/*
 * deadlock_monitor_init:
 *   mon'u ilklendirir (mutex init, sayaclari sifirlama).
 *
 * Donus: STATUS_OK / STATUS_ERROR (pthread_mutex_init basarisizsa).
 */
status_t deadlock_monitor_init(deadlock_monitor_t *mon);

/* deadlock_monitor_destroy: mon ile iliskili kaynaklari serbest birakir. */
void deadlock_monitor_destroy(deadlock_monitor_t *mon);

/*
 * deadlock_mark_waiting:
 *   "thread_id, resource_name kaynagini bekliyor" bilgisini kaydeder.
 *
 * Parametreler:
 *   mon           - izleyici (NULL olamaz)
 *   thread_id     - "P1", "C3" gibi (NUL-sonlandirilmis)
 *   resource_name - 'A', 'B' gibi tampon kimligi
 *
 * THREAD GUVENLIGI: Bu fonksiyon, birden fazla thread tarafindan
 * ESZAMANLI cagrilabileceginden dahili mutex ile korunmalidir.
 */
void deadlock_mark_waiting(deadlock_monitor_t *mon, const char *thread_id, char resource_name);

/*
 * deadlock_mark_acquired:
 *   "thread_id artik resource_name kaynagini BEKLEMIYOR, ELINDE TUTUYOR"
 *   bilgisini kaydeder (waiting_for temizlenir, held_by set edilir).
 */
void deadlock_mark_acquired(deadlock_monitor_t *mon, const char *thread_id, char resource_name);

/*
 * deadlock_mark_released:
 *   "thread_id, resource_name kaynagini BIRAKTI" bilgisini kaydeder
 *   (held_by temizlenir).
 */
void deadlock_mark_released(deadlock_monitor_t *mon, const char *thread_id, char resource_name);

/*
 * deadlock_check_cycle:
 *   Guncel bekleme grafiginde dongusel bekleme (circular wait) olup
 *   olmadigini kontrol eder.
 *
 * ODEV PDF'I UYUMLULUGU (Bolum 1.d): Bu fonksiyonun gerceklenmesi, ödevin
 * istedigi UC alt-kriteri BIRLIKTE karsilamalidir:
 *   1) Dongusel bekleme (circular wait)   -> waiting_for grafiginde DFS
 *      ile tespit edilen dongunun kendisi.
 *   2) Bloke olmus thread'ler              -> dongudeki her dugum zaten
 *      deadlock_mark_waiting() ile isaretlenmis, yani buffer_put/get
 *      icinde bloke olmus bir thread'dir.
 *   3) Kaynak cekismesi (resource contention) -> dongu tespit edilirken
 *      ayni kaynagi (resource_name) bekleyen TUM thread'ler de logger'a
 *      (logger_log_deadlock detay metni icinde) raporlanmalidir, sadece
 *      dongudeki ilk cift degil.
 * Yani 'logger' parametresine gecilen detay metni, sadece "dongu var"
 * demekle kalmayip HANGI thread'lerin HANGI kaynaklari bekledigini de
 * (orn. "P1 bekliyor: B (elinde: A), C3 bekliyor: A (elinde: B)")
 * icermelidir.
 *
 * Parametreler:
 *   mon    - izleyici
 *   logger - dongu bulunursa detaylari loglamak icin (logger_log_deadlock);
 *            NULL gecilirse loglama atlanir
 *
 * Donus: true  - en az bir dongu (kilitlenme) tespit edildi
 *        false - kilitlenme yok
 *
 * TODO(Ahmet): Bekleme Grafigi uzerinde DFS tabanli dongu tespiti uygula.
 * (Bkz. odev PDF'i Bolum 1.d — "Bekleme Grafigi (Wait-for Graph)".)
 */
bool deadlock_check_cycle(deadlock_monitor_t *mon, logger_t *logger);

/*
 * deadlock_monitor_args_t:
 *   deadlock_monitor_thread_main'e TEK BIR void* arguman gecebilmek icin
 *   gereken alanlari bir araya toplayan yardimci paket. main.c bunu
 *   yiginda olusturup pthread_create'e &args olarak verir.
 */
typedef struct {
    deadlock_monitor_t *monitor;
    logger_t *logger;
    stats_t *stats;
    int check_interval_ms;           /* periyodik kontrol araligi, orn. 500 */
    volatile sig_atomic_t *shutdown_flag;
} deadlock_monitor_args_t;

/*
 * deadlock_monitor_thread_main:
 *   Ayri bir thread olarak calisir; is_shutdown_requested() true olana
 *   kadar periyodik olarak deadlock_check_cycle() cagirir, dongu
 *   bulunursa stats_record_deadlock(args->stats) cagirir.
 *
 * Parametre: arg - (deadlock_monitor_args_t *)
 * Donus: her zaman NULL.
 *
 * TODO(Ahmet): while (!is_shutdown_requested()) { check; sleep_ms(...); }
 */
void *deadlock_monitor_thread_main(void *arg);

#endif /* DEADLOCK_H */
