# TASKS.md — Görev Dağılımı

Bu belge, `Isletim_Sistemleri_Gorev_Dagilimi.pdf` dosyasındaki ekip görev
planının özetidir (resmî PDF'in yerine geçmez — anlaşmazlık durumunda PDF
esastır). Ortak teknik sözleşme için bkz. **[INTERFACES.md](INTERFACES.md)**.

Her ekip üyesi **sadece kendi bölümündeki dosyaları** değiştirmelidir.
Ortak header'lardaki (`src/common/types.h` ve diğer `.h` dosyaları)
imzalar **değiştirilmez** — arayüz değişikliği gerekiyorsa ekiple önce
konuşulur.

---

## Ahmet Aziz Uyar (b241210023) — Proje yöneticisi, ana sistem ve entegrasyon

**Branch:** `ahmet-core`

**Dosyalar:**
- `src/main.c`
- `src/producer.c` / `src/producer.h`
- `src/consumer.c` / `src/consumer.h`
- `src/buffer.c` / `src/buffer.h`
- `src/deadlock.c` / `src/deadlock.h`
- `src/common/types.h`, `src/common/utils.c` / `src/common/utils.h`

**Yapılacaklar:**
- Üretici, tüketici ve "tüketip başka tampona üreten" (consumer-producer)
  thread sistemini C ve POSIX pthread ile gerçekleştirmek.
- Sınırlı tampon, dolu/boş bekleme, mutex/semafor ve kritik bölge
  korumasını gerçekleştirmek.
- Kilitlenme tespiti: döngüsel bekleme, bloke thread ve kaynak çekişmesini
  izlemek; Deney 3 için kontrollü kilitlenme senaryosu oluşturmak
  (bkz. INTERFACES.md §10, Muhammed Aziz ile koordineli).
- Programın başlatılması, süreye bağlı güvenli sonlandırılması (bkz.
  INTERFACES.md §9), ölçüm noktalarının eklenmesi ve tüm modüllerin
  entegrasyonu.
- Pull request'leri kontrol etmek; `make` ile derleme, beş deneyin
  doğrulanması ve GitHub/SABİS teslimini yönetmek.

---

## Muhammed Aziz Kul (B251208026) — Yapılandırma ayrıştırıcısı, deneyler

**Branch:** `muhammed-config`

**Dosyalar:**
- `src/config.c` / `src/config.h`
- `configs/experiment1.txt` ... `experiment5.txt`
- `results/`

**Yapılacaklar:**
1. **Configuration Parser**: Ödev PDF'i sayfa 3'teki biçimi (`A[22]`,
   `B[12]`, `t:20`, `P1>A`, `A>C1`, `B>C3>A`, `P1:2` gibi satırlar) C
   dilinde oku. Tampon boyutları, thread kimlikleri, giriş/çıkış
   bağlantıları, çalışma süresi (saniye) ve thread aralıklarını
   (milisaniye) `system_config_t`'ye aktar (bkz. `src/config.h` ve
   `src/common/types.h`). Geçersiz boyut, tanımsız tampon, eksik
   zamanlama ve en az 3 thread şartını kontrol et. Yorum (`//`, `#`) ve
   boş satırları destekle (`common/utils.h` yardımcıları hazır).
2. **Deney dosyaları ve gerçek çıktılar**: `configs/README.md`'deki beş
   deney parametresine göre `experiment1.txt`–`experiment5.txt`
   dosyalarını doldur (her birinde `t:60`). Deney 3'ün kilitlenme
   davranışını Ahmet ile koordine et. Ana sistem hazır olduğunda
   deneyleri çalıştır, gerçek terminal çıktılarını ve ölçümleri
   `results/` altında sakla; Suat'a ilet.

**Yapay zekâ ile çalışma talimatı** (ödev PDF'i / görev dağılımı PDF'i
gereği): Proje PDF'ini, görev dağılımı PDF'ini ve bu depodaki
`INTERFACES.md` + `src/config.h` dosyasını incele. Yalnızca yukarıdaki
dosyaları C dilinde geliştirmene yardımcı olunmalı. Türkçe yorumlar ekle,
mevcut arayüzleri (başka `.h` dosyalarını) değiştirme, geçerli ve hatalı
girdilerle test örnekleri ver. **Deney sonuçlarını uydurma.**

**Tamamlanma ölçütü:** Parser örnek dosyaları (`configs/sample.txt` dahil)
doğru okumalı; beş deney dosyası yönergeyle uyumlu olmalı. Kendi
hesabından commit yap ve Pull Request aç.

---

## Suat Yikit (B251208011) — Loglama, istatistik, rapor ve derleme

**Branch:** `suat-logging`

**Dosyalar:**
- `src/logger.c` / `src/logger.h`
- `src/stats.c` / `src/stats.h`
- `Makefile`
- `README.md`
- `docs/REPORT.pdf`

**Yapılacaklar:**
1. **Loglama ve istatistik modülleri**: Thread-safe loglama geliştir;
   üretim, tüketim, kilit alma/bırakma ve deadlock olaylarını zaman
   bilgisiyle kaydet (bkz. `src/logger.h`). Ahmet'in sağlayacağı olay ve
   süre ölçümlerinden throughput, ortalama bekleme süresi, thread bloke
   olma süreleri ve deadlock sıklığını hesapla (bkz. `src/stats.h`).
   Paylaşılan sayaçları güvenli (mutex korumalı) güncelle. CPU kullanımı
   isteğe bağlıdır.
2. **Makefile ve dokümantasyon**: Başlangıç `Makefile` zaten bu depoda
   mevcut ve Linux'ta `make`/`make clean` ile derlenebilir durumda
   test edilmiştir (bkz. kök dizindeki `Makefile`); yeni kaynak dosyası
   eklendikçe (örn. `src/*.c`) otomatik derlenir, değişiklik gerekmez.
   Gerekirse dosya listesini/hedefleri Ahmet ile doğrula. `README.md`'de
   derleme, çalıştırma ve deney komutlarını açıkla (iskelet zaten bir
   taslak içeriyor, güncelleyebilirsin).
3. **Teknik rapor**: 6–10 sayfalık raporu hazırla — giriş, tasarım
   yaklaşımı, senkronizasyon tasarımı, deadlock tespit yöntemi, deneyler,
   performans değerlendirmesi, sonuç (bkz. `docs/README.md`). Kapakta üç
   üyenin adı bulunmalı; rapor kaynak kod içermemeli. Gerçek tasarım ve
   deney verilerini ekipten (Ahmet'in tasarımı, Muhammed Aziz'in
   `results/` çıktıları) al.

**Yapay zekâ ile çalışma talimatı**: Proje PDF'ini, görev dağılımı PDF'ini
ve `INTERFACES.md` + `src/logger.h` + `src/stats.h` dosyalarını incele.
Yalnızca yukarıdaki dosyaları geliştirmene yardımcı olunmalı. C
kodlarında Türkçe yorum kullan, modülleri thread-safe tasarla ve test et.
Raporu gerçek tasarım ve ölçümlere dayandır; **sonuç uydurma.**

**Tamamlanma ölçütü:** Loglar karışmamalı, metrikler doğru hesaplanmalı,
`make` çalışmalı ve rapor yönergeye uygun olmalı. Kendi hesabından commit
yap ve Pull Request aç.

---

## Tüm ekip için ortak kurallar

- Kodlamadan önce bu depodaki ortak `.h` dosyalarını ve
  `INTERFACES.md`'yi inceleyin. Arayüz değişikliklerini birlikte
  kararlaştırın.
- Herkes kendi branch'inde çalışır; `main` dalına birleştirmeyi **Ahmet**
  yapar. Her üye kendi hesabından **en az bir gerçek commit** yapmalıdır
  (aksi halde o üye 0 olarak değerlendirilir).
- Kodlar **C dilinde**, **Türkçe açıklama satırlarıyla** ve **modüler**
  biçimde yazılmalıdır. Her üye kendi kodunu anlayıp test etmelidir.
  Yapay zekâ kullanımında ders kurallarına uyulmalıdır.
- GitHub reposu **grup adıyla** olmalı; ders yürütücülerine/yardımcılarına
  **sadece okuma** yetkisi verilmeli. İki ödev PDF'i depoya dahil edilmez
  (`.gitignore`'da listelenmiştir).
- SABİS teslimi: kaynak dosyaları (`src/` altındaki tüm `.c`/`.h`),
  `Makefile`, `README.md`, PDF teknik rapor (`docs/REPORT.pdf`) ve
  çalışan uygulamanın terminal çıktısı.
- Resmî son teslim: **27 Aralık 2026, 23:59**.
