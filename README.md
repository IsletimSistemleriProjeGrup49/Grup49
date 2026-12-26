# Grup49 — İşletim Sistemleri Dönem Projesi

Üretici–Tüketici (Producer–Consumer) sistemi: sınırlı paylaşılan
tamponlar, POSIX thread senkronizasyonu ve kilitlenme (deadlock) tespiti.

Sakarya Üniversitesi Bilgisayar Mühendisliği Bölümü,
2026–2027 Güz İşletim Sistemleri Dersi Projesi.

## Ekip

- **Ahmet Aziz Uyar (b241210023)** — Proje yöneticisi, ana sistem ve
  entegrasyon (`main`, `producer`, `consumer`, `buffer`, `deadlock`)
- **Muhammed Aziz Kul (B251208026)** — Yapılandırma ayrıştırıcısı
  (`config`), deney dosyaları
- **Suat Yikit (B251208011)** — Loglama (`logger`), istatistik (`stats`),
  Makefile/README, teknik rapor

Detaylı görev listesi: **[TASKS.md](TASKS.md)**
Ortak arayüzler ve entegrasyon kuralları: **[INTERFACES.md](INTERFACES.md)**

## Dizin yapısı

```
.
├── Makefile
├── README.md
├── INTERFACES.md        # ortak arayuz sozlesmesi
├── TASKS.md              # kisi bazli gorev dagilimi
├── configs/              # yapilandirma dosyalari      (Muhammed Aziz)
├── results/              # deney ciktilari              (Muhammed Aziz)
├── docs/                 # teknik rapor (rapor.pdf)    (Suat)
└── src/
    ├── main.c                     (Ahmet)
    ├── producer.c / producer.h    (Ahmet)
    ├── consumer.c / consumer.h    (Ahmet)
    ├── buffer.c   / buffer.h      (Ahmet)
    ├── deadlock.c / deadlock.h    (Ahmet)
    ├── config.c   / config.h      (Muhammed Aziz)
    ├── logger.c   / logger.h      (Suat)
    ├── stats.c    / stats.h       (Suat)
    └── common/
        ├── types.h                # ortak veri tipleri  (Ahmet)
        └── utils.c / utils.h      # ortak yardimcilar
```

## Derleme (Linux, gcc + pthread gerekir)

```bash
make        # bin/uretici_tuketici_sistemi dosyasini olusturur
make clean  # derleme ciktilarini temizler
```

Bir `.c` veya `.h` dosyası değiştiğinde `make` yalnızca etkilenen dosyaları
yeniden derler.

## Çalıştırma

```bash
./bin/uretici_tuketici_sistemi <yapilandirma_dosyasi>
./bin/uretici_tuketici_sistemi configs/sample.txt        # ödevdeki örnek (20 sn)
./bin/uretici_tuketici_sistemi configs/experiment3.txt   # Deney 3 (60 sn)
```

Olaylar hem terminale hem de çalışma dizinindeki `run.log` dosyasına yazılır;
süre dolduğunda performans raporu basılır. `Ctrl+C` programı erken ama güvenli
biçimde sonlandırır.

## Deneyler

| Dosya | Senaryo |
|---|---|
| `configs/experiment1.txt` | Düşük yük |
| `configs/experiment2.txt` | Yüksek yük |
| `configs/experiment3.txt` | Kilitlenme (kasıtlı) |
| `configs/experiment4.txt` | Darboğaz |
| `configs/experiment5.txt` | Döngüsel bağımlılık |

Parametreler için [configs/README.md](configs/README.md), gerçek çıktılar için
[results/README.md](results/README.md), değerlendirme için
[docs/rapor.pdf](docs/rapor.pdf).

## Özellikler

- Üretici, tüketici ve tüketip başka tampona üreten thread rolleri
- Tampon başına bir mutex ve iki koşul değişkeni ile sınırlı tampon
- Bekleme grafiği (wait-for graph) ile kilitlenme tespiti; döngü, bloke
  thread'ler ve kaynak çekişmesi loglanır, her kilitlenme bir kez sayılır
- Zaman aşımı ile kilitlenmeden çıkma ve güvenli sonlandırma
- Verim, ortalama bekleme, toplam bloke olma süresi ve kilitlenme sayısı

**Bilinen sınır:** İzleyici, kilitler üzerindeki döngüleri bulur. Bütün
tamponların dolmasından kaynaklanan tıkanma kilitlenme olarak raporlanmaz.

Mimari ve modül arayüzleri: [INTERFACES.md](INTERFACES.md)
