# INTERFACES.md — Ortak Arayüzler ve Entegrasyon Kuralları

Bu belge, Grup49 İşletim Sistemleri dönem projesinin **ortak sözleşmesidir**.
Üç ekip üyesi de — Ahmet Aziz Uyar (b241210023), Muhammed Aziz Kul
(B251208026), Suat Yikit (B251208011) — kendi modüllerini bu belgede
tanımlanan arayüzlere göre geliştirir (belge genelinde kısa adlar
kullanılır; bkz. §3'teki eşleme). Buradaki imzalar (fonksiyon
prototipleri, struct alanları) **tek taraflı değiştirilemez** — bir
değişiklik gerekiyorsa önce ekip ile konuşulur, çünkü `src/common/types.h`
ve her modülün `.h` dosyası diğer herkesin kodunu etkiler.

Kaynak: `Isletim_Sistemleri_2026_Donem_Projesi.pdf` (ödev yönergesi) ve
`Isletim_Sistemleri_Gorev_Dagilimi.pdf` (ekip görev planı). Bu iki PDF
sadece yerel referans içindir, GitHub'a yüklenmez (bkz. `.gitignore`).

---

## 1. Genel Mimari

```
configs/*.txt                          (Muhammed Aziz hazırlar)
      │
      ▼  config_load()
system_config_t  ──────────────────────────────────────────┐
      │                                                     │
      ▼  main.c (Ahmet)                                     │
  ┌─────────────────────────────────────────────────────┐   │
  │ bounded_buffer_t buffers[]   (buffer_init)           │   │
  │ thread_context_t contexts[]  (her thread icin)       │   │
  └─────────────────────────────────────────────────────┘   │
      │ pthread_create                                      │
      ▼                                                     │
  producer_thread_main()  /  consumer_thread_main()  (Ahmet)│
      │  buffer_put / buffer_get                            │
      │  deadlock_mark_waiting / acquired / released        │
      │  logger_log_produce / logger_log_consume            │
      │  stats_record_produce / stats_record_consume        │
      ▼                                                     │
  deadlock_monitor_thread_main()  (Ahmet) ─── periyodik ────┘
      │  deadlock_check_cycle() -> logger_log_deadlock()
      │                         -> stats_record_deadlock()
      ▼
  stats_print_report()  (Suat)   /   run.log (Suat)
```

Veri akışı tek yönlüdür: **config → main → producer/consumer → buffer**,
yan tarafta **logger** ve **stats** her olayı pasif olarak kaydeder,
**deadlock** ise bağımsız bir gözlemci olarak çalışır.

---

## 2. Ortak Veri Tipleri (`src/common/types.h`)

Tüm modüllerin paylaştığı tek header. Özet:

| Tip | Ne için |
|---|---|
| `status_t` | Hemen her fonksiyonun dönüş kodu (`STATUS_OK`, `STATUS_ERROR`, `STATUS_SHUTDOWN`, ...) |
| `thread_role_t` | `THREAD_ROLE_PRODUCER` / `CONSUMER` / `CONSUMER_PRODUCER` |
| `buffer_config_t` | `{ name, capacity }` — bir tamponun yapılandırması |
| `thread_config_t` | `{ id, role, input_buffer_name, output_buffer_name, interval_ms }` |
| `system_config_t` | `config_load()`'un ürettiği tam anlık görüntü (tamponlar + thread'ler + `runtime_seconds`) |
| `thread_context_t` | main.c'nin her thread için hazırladığı, `pthread_create`'e geçirilen paket (config kopyası + paylaşılan nesnelere işaretçiler) |
| `bounded_buffer_t`, `logger_t`, `stats_t`, `deadlock_monitor_t` | Diğer modüllerin kendi `.h` dosyalarında tam tanımlanan, burada sadece ileri bildirilen (opaque) tipler |

**Neden burada toplandı?** `thread_context_t`, dört farklı modülün (buffer,
logger, stats, deadlock) nesnelerine işaretçi tuttuğu için, döngüsel
`#include` sorununu önlemek amacıyla o dört tip burada sadece
`typedef struct X X_t;` şeklinde ileri bildirilir; tam tanımları kendi
header'larındadır (`buffer.h`, `logger.h`, `stats.h`, `deadlock.h`).

---

## 3. Modül Özeti ve Sorumluluklar

**Ekip (tam ad / öğrenci no):**
- **Ahmet** = Ahmet Aziz Uyar (b241210023)
- **Muhammed Aziz** = Muhammed Aziz Kul (B251208026)
- **Suat** = Suat Yikit (B251208011)

(Aşağıdaki tabloda ve belge genelinde kısa adlar kullanılmıştır; resmî
kimlik için bkz. yukarıdaki eşleme ve [README.md](README.md) "Ekip"
bölümü.)

| Modül | Dosyalar | Sorumlu | Branch |
|---|---|---|---|
| Ana sistem / entegrasyon | `src/main.c` | Ahmet | `ahmet-core` |
| Üretici | `src/producer.c/.h` | Ahmet | `ahmet-core` |
| Tüketici | `src/consumer.c/.h` | Ahmet | `ahmet-core` |
| Sınırlı tampon | `src/buffer.c/.h` | Ahmet | `ahmet-core` |
| Kilitlenme tespiti | `src/deadlock.c/.h` | Ahmet | `ahmet-core` |
| Ortak tipler/yardımcılar | `src/common/types.h`, `src/common/utils.c/.h` | Ahmet | `ahmet-core` |
| Yapılandırma ayrıştırıcı | `src/config.c/.h`, `configs/*.txt` | Muhammed Aziz | `muhammed-config` |
| Loglama | `src/logger.c/.h` | Suat | `suat-logging` |
| İstatistik | `src/stats.c/.h` | Suat | `suat-logging` |
| Makefile / README / Rapor | `Makefile`, `README.md`, `docs/rapor.pdf` | Suat | `suat-logging` |

Detaylı görev listesi için **[TASKS.md](TASKS.md)** dosyasına bakın.

---

## 4. Modül Arayüzleri (kısa referans)

Tam parametre/dönüş açıklamaları ilgili `.h` dosyalarındaki Türkçe
yorumlardadır; burada sadece imzalar listelenmiştir.

### `buffer.h`
```c
status_t buffer_init(bounded_buffer_t *buf, char name, int capacity);
void     buffer_destroy(bounded_buffer_t *buf);
status_t buffer_put(bounded_buffer_t *buf, int value);
status_t buffer_get(bounded_buffer_t *buf, int *out_value);
bool     buffer_is_full(bounded_buffer_t *buf);
bool     buffer_is_empty(bounded_buffer_t *buf);
void     buffer_shutdown_wake_all(bounded_buffer_t *buf);
```

### `producer.h` / `consumer.h`
```c
void *producer_thread_main(void *arg);   /* arg: thread_context_t* */
void *consumer_thread_main(void *arg);   /* arg: thread_context_t* */
```

### `deadlock.h`
```c
status_t deadlock_monitor_init(deadlock_monitor_t *mon);
void     deadlock_monitor_destroy(deadlock_monitor_t *mon);
void     deadlock_mark_waiting(deadlock_monitor_t *mon, const char *thread_id, char resource_name);
void     deadlock_mark_acquired(deadlock_monitor_t *mon, const char *thread_id, char resource_name);
void     deadlock_mark_released(deadlock_monitor_t *mon, const char *thread_id, char resource_name);
bool     deadlock_check_cycle(deadlock_monitor_t *mon, logger_t *logger);
void    *deadlock_monitor_thread_main(void *arg);  /* arg: deadlock_monitor_args_t* */
```

### `config.h`
```c
status_t config_load(const char *path, system_config_t *out_config);
status_t config_validate(const system_config_t *config);
void     config_print(const system_config_t *config, FILE *out);
int      config_find_buffer_index(const system_config_t *config, char buffer_name);
```

### `logger.h`
```c
status_t logger_init(logger_t *logger, const char *log_file_path, bool also_log_to_stdout);
void     logger_destroy(logger_t *logger);
void     logger_log(logger_t *logger, log_level_t level, const char *thread_id, const char *fmt, ...);
void     logger_log_produce(logger_t *logger, const char *thread_id, char buffer_name, int value);
void     logger_log_consume(logger_t *logger, const char *thread_id, char buffer_name, int value);
void     logger_log_lock_acquire(logger_t *logger, const char *thread_id, char resource_name);
void     logger_log_lock_release(logger_t *logger, const char *thread_id, char resource_name);
void     logger_log_deadlock(logger_t *logger, const char *detail);
```

### `stats.h`
```c
status_t stats_init(stats_t *stats);
void     stats_destroy(stats_t *stats);
void     stats_record_produce(stats_t *stats);
void     stats_record_consume(stats_t *stats);
void     stats_record_wait_time(stats_t *stats, double wait_ms);
void     stats_record_block_time(stats_t *stats, double block_ms);
void     stats_record_deadlock(stats_t *stats);
double   stats_get_throughput(stats_t *stats);
double   stats_get_avg_wait_time_ms(stats_t *stats);
void     stats_print_report(stats_t *stats, FILE *out);
```

### `common/utils.h` (tam gerçeklenmiş)
```c
long     current_time_ms(void);
void     current_wall_clock_string(char *out_buffer, size_t out_buffer_len);
void     sleep_ms(int milliseconds);
void     trim_whitespace(char *line);
bool     is_blank_or_comment_line(const char *line);
void     request_shutdown(void);
bool     is_shutdown_requested(void);
volatile sig_atomic_t *get_shutdown_flag_ptr(void);
```

---

## 5. Çağrı Sırası Kuralı (producer/consumer ↔ buffer ↔ deadlock ↔ logger ↔ stats)

`buffer.c` **hiçbir şekilde** logger/stats/deadlock modüllerini çağırmaz —
tamamen bağımsızdır. Bu dört modülü **birbirine bağlayan** taraf,
`producer.c`/`consumer.c` içindeki döngüdür. Bir üretim adımının TAM
mantıksal sırası şöyledir (kilit altındaki gerçek uygulama için aşağıdaki
"Uygulama notu"na bakın):

```c
long t0 = current_time_ms();
deadlock_mark_waiting(ctx->deadlock_monitor, ctx->config.id, ctx->output_buffer->name);

status_t rc = buffer_put(ctx->output_buffer, value);

double elapsed_ms = (double)(current_time_ms() - t0);
stats_record_wait_time(ctx->stats, elapsed_ms);   /* -> ortalama bekleme suresi metrigi */
stats_record_block_time(ctx->stats, elapsed_ms);  /* -> kumulatif bloke olma suresi metrigi */

if (rc == STATUS_SHUTDOWN) {
    break;                       /* donguyu sonlandir */
}

deadlock_mark_acquired(ctx->deadlock_monitor, ctx->config.id, ctx->output_buffer->name);
logger_log_lock_acquire(ctx->logger, ctx->config.id, ctx->output_buffer->name);

/* ... kritik bolge / veri yazimi buffer_put icinde zaten yapildi ... */

deadlock_mark_released(ctx->deadlock_monitor, ctx->config.id, ctx->output_buffer->name);
logger_log_lock_release(ctx->logger, ctx->config.id, ctx->output_buffer->name);
logger_log_produce(ctx->logger, ctx->config.id, ctx->output_buffer->name, value);
stats_record_produce(ctx->stats);

sleep_ms(ctx->config.interval_ms);
```

Tüketici (`consumer.c`) için simetriği geçerlidir (`buffer_get` +
`logger_log_consume` + `stats_record_consume`). `THREAD_ROLE_CONSUMER_PRODUCER`
rolünde bu blok **iki kez** çalışır (önce `input_buffer`'dan `buffer_get`,
sonra işlenmiş değer için `output_buffer`'a `buffer_put`).

**Uygulama notu (kayıtların kilit altında tutulması):** Yukarıdaki taslakta
`acquired`/`released` işaretleri `buffer_put` kilidi bıraktıktan **sonra**
yapılır; bu, kilidi o anda gerçekten tutan başka bir thread'in izleyicideki
sahiplik kaydını ezebilir ve gerçek bir kilitlenmenin kaçırılmasına yol
açabilir. Bu nedenle `producer.c`/`consumer.c` aynı adımları
`buffer_lock` → `buffer_wait_not_full_locked` / `buffer_wait_not_empty_locked`
→ kayıtlar + veri işlemi → `buffer_unlock` sırasıyla uygular; tüm
"kilidini aldı/bıraktı" kayıtları kilit gerçekten eldeyken yazılır.
`buffer_put`/`buffer_get` genel arayüz olarak değişmeden durur.

**Tek ölçüm, iki metrik:** `stats_record_wait_time` ve
`stats_record_block_time` kasıtlı olarak **aynı** `elapsed_ms` değeriyle
çağrılır — `buffer.c` logger/stats'tan bağımsız kaldığı için bloke süresi
sadece çağıran tarafta (`buffer_put`/`buffer_get` çağrısının öncesi ve
sonrası arasındaki fark) ölçülebilir. Bu tek ölçüm, `stats.c` içinde iki
farklı biçimde biriktirilir: `stats_record_wait_time` **ortalama bekleme
süresi** metriği için, `stats_record_block_time` ise **kümülatif bloke
olma süresi** metriği için (bkz. `src/stats.h`'deki ayrıntılı açıklama).

---

## 6. Thread Güvenliği Kuralları

1. **Tampon başına kilitleme**: Her `bounded_buffer_t` kendi
   `pthread_mutex_t` + 2 `pthread_cond_t`'sine sahiptir. İki farklı tampon
   birbirini bloklamaz.
2. **Paylaşılan tekil nesneler** (`logger_t`, `stats_t`,
   `deadlock_monitor_t`): Programda **tek bir örnek** vardır, tüm
   thread'ler aynı işaretçiyi paylaşır. Bu modüllerin **her public
   fonksiyonu kendi içinde mutex ile korunmalıdır** — çağıran taraf
   (producer/consumer) herhangi bir ek kilitleme yapmaz.
3. **`system_config_t` salt okunurdur**: `config_load()` döndükten ve
   thread'ler başladıktan sonra hiçbir thread bu yapıyı değiştirmez;
   sadece `thread_context_t.config` (kopya) okunur.
4. **`thread_context_t` thread'e özeldir**: `handle` ve `config` alanları
   sadece o thread'i oluşturan main.c tarafından yazılır; thread'in
   kendisi sadece okur (kendi `output_buffer`/`input_buffer` işaretçileri
   hariç, onlar zaten paylaşılan nesnelere işaret eder).
5. **Kilit sırası (lock ordering)**: `consumer.c`'de
   `THREAD_ROLE_CONSUMER_PRODUCER` rolü iki tampon kilidini aynı anda
   gerektirebilir. Bkz. Bölüm 8 (Deney 3 / Kilitlenme tasarımı).

---

## 7. Zaman Birimleri Kuralları

| Alan / Fonksiyon | Birim |
|---|---|
| `thread_config_t.interval_ms`, `sleep_ms()` | **milisaniye (ms)** |
| `system_config_t.runtime_seconds`, config dosyasındaki `t:20` | **saniye (sn)** |
| `current_time_ms()` | **milisaniye**, ama **monotonik** (takvim saati DEĞİL — sadece iki çağrı arasındaki fark anlamlıdır) |
| `current_wall_clock_string()` | log satırları için **HH:MM:SS.mmm** (takvim saati) |
| `stats_t` içindeki süre alanları (`total_wait_time_ms`, `total_block_time_ms`) | **milisaniye, `double`** |

**Karıştırılmaması gereken nokta**: Config dosyasındaki `P1:2` türü
satırlar **milisaniye**, ama `t:20` **saniye**dir (ödev PDF'i sayfa 3'teki
örnek bunu açıkça gösterir). `config_load()` bu ayrımı doğru yapmalıdır.

---

## 8. Kaynak Sahipliği Kuralları

| Nesne | Sahibi | Yaşam süresi |
|---|---|---|
| `system_config_t config` | `main()` yerel değişkeni | `config_load()`'dan `main()` sonuna kadar; thread'ler başladıktan sonra **değiştirilmez** |
| `bounded_buffer_t buffers[]` | `main()` yerel dizisi | `buffer_init()`'ten, tüm thread'ler `pthread_join` edilene kadar `buffer_destroy()` çağrılamaz |
| `thread_context_t contexts[]` | `main()` yerel dizisi | İlgili thread `pthread_join` edilene kadar geçerli |
| `logger_t`, `stats_t`, `deadlock_monitor_t` | `main()` yerel değişkenleri, **tüm thread'ler arasında paylaşılır** | Tüm thread'ler bitene kadar yaşar; `*_destroy()` sadece en son çağrılır |
| `pthread_t` handle'lar | İlgili `thread_context_t` | `pthread_create` ile doldurulur, `pthread_join` ile tüketilir |

main.c, hiçbir paylaşılan nesneyi thread'ler çalışırken serbest bırakmaz;
tüm `*_destroy()` çağrıları **son** `pthread_join`'den **sonra** yapılır.

---

## 9. Güvenli Sonlandırma Protokolü

Bkz. `src/common/utils.h` içindeki detaylı yorum. Özet:

1. `main()`, `config.runtime_seconds` kadar bekler **veya** kullanıcı
   `Ctrl+C` (SIGINT) basar.
2. Her iki durumda da `request_shutdown()` çağrılır (bayrak set edilir).
3. `main()`, **her tampon için** `buffer_shutdown_wake_all()` çağırarak
   `buffer_put`/`buffer_get` içinde bloke kalmış tüm thread'leri uyandırır.
4. `buffer_put`/`buffer_get`, uyandıklarında `is_shutdown_requested()`
   kontrolü yapar; `true` ise `STATUS_SHUTDOWN` döner.
5. `producer_thread_main`/`consumer_thread_main`, `STATUS_SHUTDOWN`
   gördüğünde döngüsünü **kendi isteğiyle** sonlandırır ve `return NULL`
   yapar — **`pthread_cancel` KULLANILMAZ**.
6. `deadlock_monitor_thread_main` de aynı bayrağı kontrol ederek döngüsünü
   sonlandırır.
7. `main()`, tüm thread'leri `pthread_join` ile bekler, ardından
   `stats_print_report()` çağırır ve kaynakları serbest bırakır.

**Ödev PDF'inin "Deney 3: Kilitlenme" senaryosunda** bazı thread'ler
kasıtlı olarak kilitlenebilir (bkz. Bölüm 10). Bu durumda o thread'ler
`runtime_seconds` dolduğunda **uyanamayabilir** — bu beklenen bir
durumdur; "Tamamlanma ölçütü" (TASKS.md) gereği programın **geri kalanı**
yine de düzgün sonlanmalıdır (deadlock, programın tamamen donmasına değil,
**tespit edilip raporlanmasına** yol açmalıdır). Bu dengeyi kurmak
`deadlock.c`/`consumer.c` tasarımının bir parçasıdır.

---

## 10. Deney 3 / Kilitlenme Tasarım Notu

Ödev PDF'i (sayfa 4) Deney 3 için: *"İş parçacığı yapısını kilitlenmeyi
yapay olarak oluşturacak şekilde tasarlayın (örn. iş parçacıkları A ve B
tamponlarının kilitlerini zıt sırada almalıdır)."*

Tasarım kararı: `THREAD_ROLE_CONSUMER_PRODUCER` thread'leri (örn. `B>C3>A`)
tek bir transfer işleminde hem `input_buffer` hem `output_buffer` kilidine
ihtiyaç duyar. Kilit alma sırası **sabit/alfabetik değil**, thread'in
kendi bağlantı yönüne (`A→B` mi `B→A` mı) bağlı tutulmalıdır; böylece
Deney 3 yapılandırmasında bazı thread'ler A'yı önce B'yi sonra, bazıları
B'yi önce A'yı sonra kilitleyerek **klasik döngüsel bekleme** oluşturur.
Uygulama `consumer.c` içindeki `transfer_one_item()` fonksiyonundadır;
`deadlock.c`'deki Bekleme Grafiği (Wait-for Graph) bu durumu tespit edip
loglar.

---

## 11. Build ve Çalıştırma

```bash
make              # bin/uretici_tuketici_sistemi olusturur
make clean        # derleme ciktilarini temizler
./bin/uretici_tuketici_sistemi configs/sample.txt
```

`configs/sample.txt`, ödev PDF'indeki örnek yapılandırmanın birebir
kopyasıdır ve `config_load()`'u geliştirirken/test ederken referans
olarak kullanılabilir.

---

## 12. Entegrasyon / Git Kuralları

- Herkes **kendi branch'inde** çalışır (`ahmet-core`, `muhammed-config`,
  `suat-logging`); `main` dalına birleştirmeyi **Ahmet** yapar.
- `src/common/types.h` veya herhangi bir `.h` dosyasındaki **imza
  değişiklikleri** PR açmadan önce ekiple konuşulmalıdır — bu dosyalar
  üç kişinin kodunu da etkiler.
- Her üye kendi hesabından **en az bir gerçek commit** yapmalı ve
  Pull Request açmalıdır (ödev PDF'i zorunlu kılıyor; commit yapmayan
  üye 0 alır).
- İki PDF (`Isletim_Sistemleri_2026_Donem_Projesi.pdf`,
  `Isletim_Sistemleri_Gorev_Dagilimi.pdf`) `.gitignore`'dadır ve GitHub'a
  **gönderilmez**.
