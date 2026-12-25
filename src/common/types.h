#ifndef COMMON_TYPES_H
#define COMMON_TYPES_H

/*
 * common/types.h
 * ----------------------------------------------------------------------
 * Bu dosya, projedeki TUM modullerin (config, buffer, producer, consumer,
 * deadlock, logger, stats, main) ORTAK KULLANDIGI veri tiplerini,
 * sabitleri ve enum'lari icerir.
 *
 * KURAL: Bu dosyadaki tanimlari hicbir ekip uyesi TEK TARAFLI degistirmez.
 * Degisiklik gerekiyorsa once ekip ile (Ahmet uzerinden) koordine edilir;
 * cunku bu yapi uc kisinin de kodunu ayni anda etkiler.
 * (Detayli sozlesme icin bkz. INTERFACES.md)
 * ----------------------------------------------------------------------
 */

#include <pthread.h>
#include <signal.h>   /* sig_atomic_t icin */
#include <stdbool.h>
#include <stddef.h>

/* ------------------------------------------------------------------ */
/* Sabitler (limitler)                                                 */
/* ------------------------------------------------------------------ */

/* Yapilandirma dosyasinda tanimlanabilecek azami paylasilan tampon sayisi
 * (ornek: A, B, ... gibi). Odev PDF'indeki ornekte 2 tampon var (A, B);
 * ileride daha fazla tampon tanimlanabilsin diye pay birakildi. */
#define MAX_BUFFERS 8

/* Yapilandirma dosyasinda tanimlanabilecek azami is parcacigi (thread)
 * sayisi (uretici + tuketici toplami). Odev geregi en az 3 olmali. */
#define MAX_THREADS 64

/* Thread kimligi icin ayrilan karakter dizisi uzunlugu (orn. "P1", "C12"). */
#define MAX_THREAD_ID_LEN 16

/* Yapilandirma dosyasindaki bir satirin azami uzunlugu. */
#define MAX_CONFIG_LINE_LEN 256

/* Dosya yolu azami uzunlugu (log dosyasi, config dosyasi vb.). */
#define MAX_PATH_LEN 260

/* ------------------------------------------------------------------ */
/* Ortak durum/donus kodu enum'u                                       */
/* ------------------------------------------------------------------ */

/*
 * status_t: Neredeyse tum modul fonksiyonlarinin donus tipidir.
 * Her fonksiyon basariyi/basarisizligi bu enum ile raporlar; boylece
 * main.c tek tip bir hata kontrolu yapabilir.
 *
 * NOT: STATUS_SHUTDOWN, bir fonksiyonun (orn. buffer_put/buffer_get)
 * normal is akisiyla degil, programin suresi doldugu icin (bkz.
 * "guvenli sonlandirma" kurali, INTERFACES.md) geri dondugunu belirtir.
 * Bu kod bir HATA degildir; cagiran thread bunu gorunce donguyusunu
 * sonlandirip return yapmalidir.
 */
typedef enum {
    STATUS_OK = 0,                 /* islem basariyla tamamlandi */
    STATUS_ERROR = -1,             /* genel/beklenmeyen hata */
    STATUS_INVALID_ARG = -2,       /* fonksiyona gecersiz parametre verildi */
    STATUS_IO_ERROR = -3,          /* dosya acma/okuma/yazma hatasi */
    STATUS_PARSE_ERROR = -4,       /* yapilandirma dosyasi sozdizimi hatasi */
    STATUS_VALIDATION_ERROR = -5,  /* yapilandirma anlamsal olarak gecersiz */
    STATUS_SHUTDOWN = -6           /* islem, program kapanisi nedeniyle iptal edildi */
} status_t;

/* ------------------------------------------------------------------ */
/* Thread rolleri                                                      */
/* ------------------------------------------------------------------ */

/*
 * thread_role_t: Yapilandirma dosyasindaki ">" zincirinden turetilir.
 *
 *   "P1>A"      -> THREAD_ROLE_PRODUCER          (sadece uretir: A'ya yazar)
 *   "A>C1"      -> THREAD_ROLE_CONSUMER          (sadece tuketir: A'dan okur)
 *   "B>C3>A"    -> THREAD_ROLE_CONSUMER_PRODUCER (B'den tuketir, isler, A'ya uretir)
 *
 * TASARIM NOTU (deadlock / Deney 3 icin onemli):
 * THREAD_ROLE_CONSUMER_PRODUCER rolundeki bir thread, tek bir "transfer"
 * isleminde HEM input_buffer HEM output_buffer kilidine ihtiyac duyabilir.
 * Farkli consumer-producer thread'leri bu iki kilidi ZIT SIRADA alirsa
 * (biri A->B, digeri B->A sirasiyla kilitliyorsa) klasik bir dongusel
 * bekleme (circular wait) olusur. Deney 3 senaryosu kasitli olarak bu
 * duruma izin verecek/olusturacak sekilde tasarlanmalidir (bkz. deadlock.h
 * ve INTERFACES.md "Deney 3" bolumu). Gercek kilitleme sirasi stratejisi
 * consumer.c icinde TODO olarak birakilmistir.
 */
typedef enum {
    THREAD_ROLE_UNKNOWN = 0,
    THREAD_ROLE_PRODUCER,
    THREAD_ROLE_CONSUMER,
    THREAD_ROLE_CONSUMER_PRODUCER
} thread_role_t;

/* ------------------------------------------------------------------ */
/* Yapilandirma veri yapilari (config.c bunlari doldurur)               */
/* ------------------------------------------------------------------ */

/* Tek bir paylasilan tamponun yapilandirmasi: isim + kapasite.
 * Ornek: "A[22]" -> { .name = 'A', .capacity = 22 } */
typedef struct {
    char name;      /* Tampon kimligi: 'A', 'B', ... (buyuk harf) */
    int capacity;   /* Tamponun eleman cinsinden azami kapasitesi (> 0) */
} buffer_config_t;

/* Tek bir thread'in yapilandirmasi.
 * Ornek: "B>C3>A" + "C3:2" satirlarindan:
 *   { .id = "C3", .role = THREAD_ROLE_CONSUMER_PRODUCER,
 *     .input_buffer_name = 'B', .output_buffer_name = 'A',
 *     .interval_ms = 2 } */
typedef struct {
    char id[MAX_THREAD_ID_LEN];  /* "P1", "C3" gibi benzersiz kimlik */
    thread_role_t role;          /* bkz. thread_role_t aciklamasi */
    char input_buffer_name;      /* tuketilen tampon; yoksa '\0' (uretici) */
    char output_buffer_name;     /* uretilen tampon; yoksa '\0' (salt tuketici) */
    int interval_ms;             /* uretim/tuketim araligi (MILISANIYE) */
} thread_config_t;

/*
 * system_config_t: config_load() tarafindan doldurulan, tum programin
 * tek bir yapilandirma anlik goruntusu (snapshot). main() bu yapiyi
 * OKUMA-AMACLI kullanir; thread'ler basladiktan sonra bu yapi
 * DEGISTIRILMEMELIDIR (bkz. "Kaynak Sahipligi" kurallari, INTERFACES.md).
 */
typedef struct {
    buffer_config_t buffers[MAX_BUFFERS];
    int buffer_count;

    thread_config_t threads[MAX_THREADS];
    int thread_count;

    int runtime_seconds; /* "t:20" -> 20 (program bu kadar SANIYE sonra durur) */
} system_config_t;

/* ------------------------------------------------------------------ */
/* Diger modullerin "opak" (opaque) ileri bildirimleri                  */
/* ------------------------------------------------------------------ */
/*
 * Bu tipler kendi header dosyalarinda (buffer.h, logger.h, stats.h,
 * deadlock.h) TAM olarak tanimlanir. Burada sadece isim/puan (pointer)
 * seviyesinde bilinmeleri yeterli, cunku thread_context_t bunlara
 * isaretci (pointer) tutar ve dongusel include sorununu onlememiz gerekir.
 */
typedef struct bounded_buffer bounded_buffer_t;
typedef struct logger logger_t;
typedef struct stats stats_t;
typedef struct deadlock_monitor deadlock_monitor_t;

/* ------------------------------------------------------------------ */
/* thread_context_t: main.c tarafindan her thread icin hazirlanan,      */
/* pthread_create'in 4. parametresi (arg) olarak gecilen paket yapi     */
/* ------------------------------------------------------------------ */
/*
 * producer_thread_main() ve consumer_thread_main() fonksiyonlari
 * (void *arg) parametresini (thread_context_t *) olarak cast eder.
 *
 * SAHIPLIK (ownership) KURALI:
 *   - Bu struct'i main.c olusturur ve YASAM SURESI main() thread'lerini
 *     pthread_join ile bekledigi ana kadar gecerlidir.
 *   - input_buffer/output_buffer, logger, stats, deadlock_monitor
 *     alanlari PAYLASILAN (shared) nesnelere isaret eder; birden fazla
 *     thread ayni anda bunlara erisir. Bu yuzden o nesnelerin kendi ic
 *     kilitleri (mutex) olmali; thread_context_t'nin kendisi kilitlenmez,
 *     sadece "hangi paylasilan nesneye eris" bilgisini tasir.
 *   - config alani bu thread'e OZELdir (kopya), bu yuzden kilitsiz
 *     okunabilir.
 */
typedef struct {
    thread_config_t config;        /* bu thread'in kendi yapilandirmasi (kopya) */

    bounded_buffer_t *input_buffer;  /* tuketilecek tampon; yoksa NULL */
    bounded_buffer_t *output_buffer; /* uretilecek tampon; yoksa NULL */

    logger_t *logger;                /* paylasilan, thread-safe logger */
    stats_t *stats;                   /* paylasilan, thread-safe istatistik sayaclari */
    deadlock_monitor_t *deadlock_monitor; /* paylasilan kilitlenme izleyici */

    pthread_t handle;                /* pthread_create ile doldurulur */

    /* Guvenli sonlandirma bayragina isaretci (bkz. common/utils.h
     * request_shutdown()/is_shutdown_requested()). Tum thread'ler AYNI
     * global bayragi paylasir; burada ayrica tasinmasinin sebebi,
     * ileride (test amacli) birden fazla bagimsiz bayrak senaryosuna
     * izin vermektir. */
    volatile sig_atomic_t *shutdown_flag;
} thread_context_t;

#endif /* COMMON_TYPES_H */
