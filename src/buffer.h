#ifndef BUFFER_H
#define BUFFER_H

/*
 * buffer.h — Paylasilan Sinirli Tampon (Bounded Buffer) Modulu
 * ----------------------------------------------------------------------
 * Sorumlu: Ahmet Aziz Uyar (b241210023) (ana sistem)
 *
 * Bu modul, uretici/tuketici thread'leri arasinda tamsayi (int) aktarimi
 * yapan, SABIT KAPASITELI, dairesel (circular) bir kuyruk gercekler.
 *
 * TASARIM:
 *   - Her bounded_buffer_t kendi mutex + 2 kosul degiskenine (not_full,
 *     not_empty) sahiptir: yani kilitleme GRANULERITESI tampon bazindadir
 *     (iki farkli tampon ayni anda, birbirini etkilemeden kilitlenebilir).
 *   - Bu modul SADECE veri yapisi + senkronizasyonu bilir; logger/stats/
 *     deadlock modullerini TANIMAZ (bagimlilik yok). Loglama ve kilitlenme
 *     izleme cagrilari, tamponu KULLANAN taraf (producer.c/consumer.c)
 *     tarafindan, kilit eldeyken yapilir (bkz. INTERFACES.md "Cagri
 *     Sirasi" bolumu).
 * ----------------------------------------------------------------------
 */

#include "common/types.h"
#include <stdbool.h>

/*
 * struct bounded_buffer: common/types.h icinde "bounded_buffer_t" olarak
 * ileri bildirimi yapilmistir; TAM tanimi burada verilir.
 */
struct bounded_buffer {
    char name;           /* 'A', 'B', ... tampon kimligi (loglama icin) */
    int *data;            /* dinamik olarak ayrilmis, capacity boyutlu dizi */
    int capacity;         /* azami eleman sayisi (config_load'dan gelir) */
    int count;            /* su an tamponda bulunan eleman sayisi */
    int head;             /* bir sonraki buffer_get'in okuyacagi indeks */
    int tail;              /* bir sonraki buffer_put'un yazacagi indeks */

    pthread_mutex_t lock;     /* count/head/tail'i korur */
    pthread_cond_t not_full;  /* ureticilerin bekledigi kosul */
    pthread_cond_t not_empty; /* tuketicilerin bekledigi kosul */

    /* Basit toplam sayaclar (stats.c'nin ayrintili metriklerinden
     * BAGIMSIZDIR; sadece hizli debug/config_print amaclidir). */
    long total_produced;
    long total_consumed;
};

/*
 * buffer_init:
 *   'buf' isaret ettigi yapiyi, verilen isim ve kapasiteyle hazirlar:
 *   data dizisini ayirir, mutex/cond degiskenlerini ilklendirir.
 *
 * Parametreler:
 *   buf      - ilklendirilecek tampon (cagiran tarafindan ayrilmis, orn.
 *              main.c'de bir dizi elemani; NULL olamaz)
 *   name     - tampon kimligi, orn. 'A' (config'den gelir)
 *   capacity - 1'den buyuk olmali; gecersizse STATUS_INVALID_ARG doner
 *
 * Donus:
 *   STATUS_OK          - basarili
 *   STATUS_INVALID_ARG - buf == NULL veya capacity <= 0
 *   STATUS_ERROR       - bellek ayirma veya pthread ilklendirme hatasi
 * Hata durumunda o ana kadar ayrilan kaynaklar serbest birakilir.
 */
status_t buffer_init(bounded_buffer_t *buf, char name, int capacity);

/*
 * buffer_destroy:
 *   buffer_init ile ayrilan tum kaynaklari serbest birakir (data dizisi,
 *   mutex, kosul degiskenleri). buf NULL olabilir (no-op).
 *
 * ONKOSUL: Bu fonksiyon cagrildiginda tamponu kullanan HICBIR thread
 * aktif olmamalidir (once pthread_join yapilmis olmali).
 */
void buffer_destroy(bounded_buffer_t *buf);

/*
 * buffer_put:
 *   'value' degerini tampona ekler. Tampon DOLU ise, yer acilana kadar (veya
 *   sonlandirma sinyali gelene kadar) BLOKE OLUR (pthread_cond_wait).
 *
 * Parametreler:
 *   buf   - hedef tampon (NULL olamaz)
 *   value - eklenecek tamsayi
 *
 * Donus:
 *   STATUS_OK          - deger basariyla eklendi
 *   STATUS_SHUTDOWN     - bekleme sirasinda program sonlandirma istegi
 *                         geldi; deger EKLENMEDI, cagiran (producer.c)
 *                         donguusunu sonlandirmalidir
 *   STATUS_INVALID_ARG - buf == NULL
 *
 * THREAD GUVENLIGI: Birden fazla uretici thread ayni tampona eszamanli
 * buffer_put cagirabilir; dahili mutex bunu guvenli hale getirir.
 *
 * NOT: Bu fonksiyon deadlock_monitor'u KENDISI cagirmaz. producer.c/
 *   consumer.c, izleyici ve log kayitlarini kilit eldeyken yapabilmek icin
 *   ayni adimlari asagidaki *_locked fonksiyonlariyla uygular.
 */
status_t buffer_put(bounded_buffer_t *buf, int value);

/*
 * buffer_get:
 *   Tampondan bir deger cikarir ve '*out_value' icine yazar. Tampon BOS
 *   ise, veri gelene kadar (veya sonlandirma sinyaline kadar) BLOKE OLUR.
 *
 * Parametreler:
 *   buf       - kaynak tampon (NULL olamaz)
 *   out_value - okunan degerin yazilacagi adres (NULL olamaz)
 *
 * Donus: buffer_put ile ayni sozlesme (STATUS_OK / STATUS_SHUTDOWN /
 *        STATUS_INVALID_ARG).
 */
status_t buffer_get(bounded_buffer_t *buf, int *out_value);

/*
 * buffer_is_full / buffer_is_empty:
 *   Anlik (snapshot) dolu/bos durumunu dondurur. Dahili mutex kisa sureli
 *   kilitlenip okunur. Cagiranlar bu sonucun DONULDUGU ANDAN SONRA
 *   degisebilecegini (TOCTOU) unutmamalidir; bu fonksiyonlar sadece
 *   gozlem/loglama/istatistik amaclidir, akis kontrolu icin DEGIL
 *   (akis kontrolu buffer_put/get icindeki kosul degiskenleriyle yapilir).
 */
bool buffer_is_full(bounded_buffer_t *buf);
bool buffer_is_empty(bounded_buffer_t *buf);

/*
 * buffer_shutdown_wake_all:
 *   not_full ve not_empty kosul degiskenlerinde BEKLEYEN TUM thread'leri
 *   uyandirir (pthread_cond_broadcast). main.c, request_shutdown()
 *   cagrildiktan hemen sonra HER tampon icin bu fonksiyonu cagirmalidir;
 *   aksi halde kalici olarak bloke olmus thread'ler asla uyanip
 *   STATUS_SHUTDOWN kontrolu yapamaz (bkz. common/utils.h sonlandirma
 *   kurali).
 */
void buffer_shutdown_wake_all(bounded_buffer_t *buf);

/* ------------------------------------------------------------------ */
/* OZEL AMACLI: dogrudan kilit erisimi (producer.c/consumer.c icin)     */
/* ------------------------------------------------------------------ */
/*
 * NEDEN GEREKLI? buffer_put/buffer_get kendi ic kilidini TEK BASINA
 * (kisa sureli) alip birakir; iki ayri cagri arasinda kilit TUTULMAZ.
 * Ancak odev PDF'inin Deney 3 senaryosu ("iş parçacıkları A ve B
 * tamponlarının kilitlerini zıt sırada almalı") GERCEK bir AB-BA
 * kilitlenmesi talep eder; bu da bir thread'in input VE output
 * tamponlarinin kilitlerini AYNI ANDA (ic ice) tutmasini gerektirir.
 * Ayrica izleyici/log kayitlarinin dogru olmasi icin uretici ve tuketici
 * thread'leri de kilidi bu fonksiyonlarla alir. buffer_put/buffer_get ayni
 * parcalardan olusan, tek cagrilik genel arayuz olarak korunur.
 *
 * buffer_lock / buffer_unlock: buf->lock'u dogrudan kilitler/birakir.
 * buffer_timed_lock: buf->lock'u EN FAZLA timeout_ms kadar beklemeyi
 *   dener; basarili olursa STATUS_OK, zaman asimi veya hata durumunda
 *   STATUS_ERROR doner (kilit ALINAMADI demektir — cagiran BASKA bir
 *   kilidi tutuyor olabilecegi icin burada SONSUZA KADAR bloke OLMAMALI;
 *   bu, kasitli AB-BA senaryosunun programi kalici kilitlemesini onler).
 * buffer_try_remove_locked / buffer_try_insert_locked: cagiran
 *   buf->lock'u ZATEN TUTUYORKEN cagrilir; BLOKE OLMAZ, tampon bos/dolu
 *   ise false doner. Basarili islemde ilgili kosul degiskenini
 *   (not_full/not_empty) sinyaller (boylece buffer_put/get icinde
 *   KENDI kilidiyle bekleyen BASKA thread'ler de dogru sekilde uyanir).
 * buffer_is_full_locked / buffer_is_empty_locked: cagiran kilidi ZATEN
 *   TUTUYORKEN dolu/bos durumunu okur (kilit tutuldugu icin sonuc kesindir).
 * buffer_wait_not_full_locked / buffer_wait_not_empty_locked: kilit
 *   TUTULURKEN cagrilir; yer/veri olana kadar kosul degiskeninde bekler
 *   (beklerken kilit birakilir, donuste TEKRAR TUTULUR). Donus: STATUS_OK
 *   veya STATUS_SHUTDOWN; HER IKI durumda da kilidi cagiran birakir.
 *   producer.c/consumer.c, "kilidi aldi/birakti" kayitlarini kilit GERCEKTEN
 *   eldeyken tutabilmek icin buffer_put/get yerine bu adimlari kullanir.
 */
status_t buffer_lock(bounded_buffer_t *buf);
status_t buffer_timed_lock(bounded_buffer_t *buf, int timeout_ms);
void buffer_unlock(bounded_buffer_t *buf);
bool buffer_try_remove_locked(bounded_buffer_t *buf, int *out_value);
bool buffer_try_insert_locked(bounded_buffer_t *buf, int value);
bool buffer_is_full_locked(const bounded_buffer_t *buf);
bool buffer_is_empty_locked(const bounded_buffer_t *buf);
status_t buffer_wait_not_full_locked(bounded_buffer_t *buf);
status_t buffer_wait_not_empty_locked(bounded_buffer_t *buf);

#endif /* BUFFER_H */
