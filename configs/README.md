# Yapılandırma Dosyaları (`configs/`)

Bu klasör, programın (`bin/uretici_tuketici_sistemi`) çalışacağı
yapılandırma (`.txt`) dosyalarını içerir. Dosya biçiminin tam tanımı için
[`src/config.h`](../src/config.h) içindeki yorumlara bakın.

**Sorumlu: Muhammed Aziz Kul (B251208026)** (bkz. [TASKS.md](../TASKS.md))

## Dosyalar

- `sample.txt` — Ödev PDF'indeki örnek yapılandırma (sayfa 3), birebir
  alınmıştır. `config_load()` fonksiyonunu geliştirirken/test ederken
  referans olarak kullanılabilir.
- `experiment1.txt` ... `experiment5.txt` — Performans deneyleri (ödev
  PDF'i Bölüm 2.c, sayfa 4 tablosu). Her dosyada **`t:60`** kullanılmalıdır.
  İçerikleri henüz **TODO**'dur; aşağıdaki tabloya göre doldurulmalıdır.

## Deney parametreleri (ödev PDF'i, sayfa 4 tablosu)

| Deney | Üreticiler | Tüketiciler | Tampon Boyutları | Ek Notlar |
|---|---|---|---|---|
| **1: Düşük yük** | 2 üretici, her biri 10 ms | 2 tüketici, her biri 10 ms | A[6] | — |
| **2: Yüksek yük** | 10 üretici, her biri 10 ms | 10 tüketici, her biri 10 ms | A[20] | — |
| **3: Kilitlenme** | 4 üretici, her biri 10 ms | 5 tüketici, her biri 10 ms | A[5], B[5] | Thread yapısını kilitlenmeyi yapay olarak oluşturacak şekilde tasarlayın (iş parçacıkları A ve B tamponlarının kilitlerini zıt sırada almalı). Bu senaryoyu Ahmet ile (consumer.c'deki kilit sırası tasarımı için) koordine edin. |
| **4: Darboğaz** | 4 üretici, her biri 50 ms | 10 tüketici, her biri 10 ms | A[5] | — |
| **5: Döngüsel bağımlılık** | 2 üretici, her biri 100 ms | 10 tüketici, her biri 10 ms | A[5], B[5] | Tüm üreticiler A üretir; 2 tüketici A'yı tüketip B üretir; 6 tüketici B'yi tüketip A üretir; 2 tüketici A'yı tüketir. |

Her deney **60 saniye** sürmelidir (`t:60`). Gerçek terminal çıktılarını ve
ölçümleri `results/` klasörü altına kaydedin (bkz.
[`results/README.md`](../results/README.md)). **Deney sonuçlarını
uydurmayın** — ana sistem hazır olduğunda gerçek çalıştırmalardan elde edin.
