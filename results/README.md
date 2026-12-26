# Deney Sonuçları (`results/`)

**Sorumlu: Muhammed Aziz Kul (B251208026)** (bkz. [TASKS.md](../TASKS.md))

Bu klasör, `configs/experiment1.txt` ... `experiment5.txt` ile Ubuntu
22.04 üzerinde yapılan 60 saniyelik **gerçek** çalıştırmaların çıktılarını
içerir (`N` = deney numarası):

- `experimentN_output.txt` — terminal çıktısının tamamı; sonunda performans
  raporu (verim, bekleme, bloke olma süresi, kilitlenme sayısı) yer alır
- `experimentN_time.txt` — `/usr/bin/time` ile ölçülen süre, CPU ve bellek
- `experimentN.log` — programın yazdığı `run.log` (terminal çıktısıyla aynı
  olaylar; `.gitignore` nedeniyle depoya girmez)
- `dogrulama.txt` — logların karşılıklı dışlama, FIFO sırası, kapasite ve
  kilitlenme sayısı açısından bağımsız kontrolü

Teknik rapordaki tablo ve grafikler bu dosyalardan üretilmiştir.
