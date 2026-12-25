#ifndef CONFIG_H
#define CONFIG_H

/*
 * config.h — Yapilandirma Dosyasi Ayristiricisi (Configuration Parser)
 * ----------------------------------------------------------------------
 * Sorumlu: Muhammed Aziz Kul (B251208026)
 *
 * Ayristirilacak dosya bicimi (odev PDF'i sayfa 3'teki ornek):
 *
 *   A[22]          // paylasilan A tamponunun boyutu
 *   B[12]          // paylasilan B tamponunun boyutu
 *   t:20           // calisma suresi (SANIYE)
 *
 *   P1>A           // P1 ureticisi A'ya uretir
 *   P2>A
 *   P3>B
 *   A>C1           // C1 tuketicisi A'dan tuketir
 *   B>C2
 *   B>C3>A         // C3 tuketicisi B'den tuketir VE A'ya uretir (zincir)
 *
 *   P1:2           // P1 her 2 MILISANIYE'de bir uretir
 *   P2:3
 *   ...
 *
 * Kurallar:
 *   - "//" veya "#" ile baslayan satirlar ve bos satirlar YOK SAYILIR
 *     (bkz. common/utils.h is_blank_or_comment_line).
 *   - Toplam thread sayisi EN AZ 3 olmalidir (odev zorunlu kosulu);
 *     degilse config_validate STATUS_VALIDATION_ERROR dondurmelidir.
 *   - Bir "X>Y" veya "X>Y>Z" satirindaki tampon isimleri (X/Z buyuk harf
 *     tek karakter), daha once "ISIM[boyut]" ile TANIMLANMIS olmalidir;
 *     aksi halde STATUS_VALIDATION_ERROR ("tanimsiz tampon").
 *   - Her thread kimliginin (P1, C3, ...) bir de "KIMLIK:aralik" satiri
 *     OLMALIDIR (eksikse STATUS_VALIDATION_ERROR — "eksik zamanlama").
 *   - Kapasite (boyut) >= 1 olmalidir; degilse STATUS_VALIDATION_ERROR
 *     ("gecersiz boyut").
 * ----------------------------------------------------------------------
 */

#include "common/types.h"
#include <stdio.h>

/*
 * config_load:
 *   'path' yolundaki yapilandirma dosyasini okur, ayristirir ve
 *   'out_config' icine yazar. Ayristirma SONUNDA otomatik olarak
 *   config_validate() de cagrilmalidir (yani config_load basarili
 *   (STATUS_OK) donerse out_config KULLANIMA HAZIR demektir).
 *
 * Parametreler:
 *   path       - yapilandirma dosyasinin yolu (NULL olamaz)
 *   out_config - sonucun yazilacagi yapi (cagiran tarafindan ayrilmis;
 *                fonksiyon baslangicinda sifirlanmalidir)
 *
 * Donus:
 *   STATUS_OK               - basarili, out_config kullanima hazir
 *   STATUS_IO_ERROR          - dosya acilamadi
 *   STATUS_PARSE_ERROR       - sozdizimi hatasi (bilinmeyen satir bicimi)
 *   STATUS_VALIDATION_ERROR  - sozdizimi dogru ama anlamsal olarak gecersiz
 *                              (yukaridaki kurallara bakin)
 *   STATUS_INVALID_ARG       - path == NULL veya out_config == NULL
 *
 * TODO(Muhammed Aziz): Dosyayi satir satir oku (fgets + MAX_CONFIG_LINE_LEN),
 * trim_whitespace/is_blank_or_comment_line uygula, ardindan her satiri
 * asagidaki kaliplardan biriyle eslestir (sscanf veya elle ayristirma ile):
 *   "%c[%d]"        -> buffer_config_t ekle
 *   "t:%d"          -> runtime_seconds
 *   "%2[A-Za-z0-9]>%2[A-Za-z0-9]>%2[A-Za-z0-9]" -> consumer_producer
 *   "%2[A-Za-z0-9]>%2[A-Za-z0-9]"                -> producer YA DA consumer
 *      (ayrim: sol taraf bir tampon ismiyse consumer, degilse producer)
 *   "%2[A-Za-z0-9]:%d" -> ilgili thread_config_t.interval_ms
 */
status_t config_load(const char *path, system_config_t *out_config);

/*
 * config_validate:
 *   Zaten doldurulmus bir system_config_t'nin anlamsal kurallara
 *   uyup uymadigini kontrol eder (yukaridaki "Kurallar" bolumu).
 *   config_load ICINDEN cagrilir; ayrica main.c/test kodu tarafindan
 *   bagimsiz olarak da cagrilabilir (orn. birim testlerinde).
 *
 * Donus: STATUS_OK veya STATUS_VALIDATION_ERROR.
 */
status_t config_validate(const system_config_t *config);

/*
 * config_print:
 *   Yuklenmis yapilandirmayi okunabilir bicimde 'out' akisina yazdirir
 *   (debug/dogrulama amacli; deney dosyalarinin dogru okundugunu
 *   terminalden teyit etmek icin kullanilabilir).
 */
void config_print(const system_config_t *config, FILE *out);

/*
 * config_find_buffer_index:
 *   config->buffers[] dizisinde 'buffer_name' isimli tamponun indeksini
 *   bulur (main.c, thread_context_t.input_buffer/output_buffer
 *   isaretcilerini kurarken kullanir). Bu fonksiyon TAM olarak
 *   gerceklenmistir (TODO degildir); basit bir dogrusal arama yapar.
 *
 * Donus: 0..buffer_count-1 arasi gecerli indeks, bulunamazsa -1.
 */
int config_find_buffer_index(const system_config_t *config, char buffer_name);

#endif /* CONFIG_H */
