# Deney Sonuçları (`results/`)

**Sorumlu: Muhammed Aziz Kul (B251208026)** (bkz. [TASKS.md](../TASKS.md))

Ana sistem (main.c + producer/consumer/buffer/deadlock) çalışır hale
geldiğinde, `configs/experiment1.txt` ... `experiment5.txt` dosyalarıyla
yapılan **gerçek** çalıştırmaların çıktıları bu klasöre kaydedilmelidir:

- Her deney için gerçek terminal çıktısı / log dosyası (örn.
  `experiment1_output.txt`, `experiment1.log`)
- `stats_print_report()` tarafından üretilen performans metrikleri
  (verim, ortalama bekleme süresi, bloke olma süresi, kilitlenme sıklığı)

Bu veriler Suat'a iletilip teknik raporun "Deneyler" ve "Performans
Değerlendirmesi" bölümlerinde kullanılacaktır. **Sonuçlar uydurulmamalı**,
gerçek çalıştırmalardan elde edilmelidir.
