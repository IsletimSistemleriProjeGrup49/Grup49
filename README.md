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
├── docs/                 # teknik rapor (REPORT.pdf)    (Suat)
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

## Çalıştırma

```bash
./bin/uretici_tuketici_sistemi configs/sample.txt
```

`configs/sample.txt`, ödev PDF'indeki örnek yapılandırmanın birebir
kopyasıdır. Deney dosyaları için bkz. `configs/README.md`.

## Durum

Bu depo şu anda bir **iskelettir**: tüm modüllerin header dosyaları,
ortak veri tipleri ve fonksiyon prototipleri tanımlanmış, `make` ile
derlenebilirliği doğrulanmıştır; fonksiyon gövdeleri `TODO` olarak
bırakılmıştır — gerçek işlevsellik ekip üyeleri tarafından
geliştirilecektir. Mimari ve sözleşme detayları için
**[INTERFACES.md](INTERFACES.md)**'ye bakın.
