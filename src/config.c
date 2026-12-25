/*
 * config.c
 * ----------------------------------------------------------------------
 * Sorumlu: Muhammed Aziz Kul (B251208026)
 * Gercek gerceklesim TODO olarak birakilmistir; bkz. config.h.
 *
 * config_find_buffer_index TAM gerceklenmistir (trivial yardimci fonksiyon,
 * ayristirma gorevinin kendisi degildir).
 * ----------------------------------------------------------------------
 */

#include "config.h"
#include "common/utils.h"

#include <string.h>

status_t config_load(const char *path, system_config_t *out_config)
{
    (void)path;

    if (out_config == NULL) {
        return STATUS_INVALID_ARG;
    }
    memset(out_config, 0, sizeof(*out_config));

    /* TODO(Muhammed Aziz): bkz. config.h ustundeki aciklama ve dosya
     * bicimi. Gercek ayristirmayi burada uygula; basarili olursa
     * config_validate(out_config) cagirip sonucunu dondur. */

    return STATUS_OK;
}

status_t config_validate(const system_config_t *config)
{
    (void)config;

    /* TODO(Muhammed Aziz): bkz. config.h "Kurallar" bolumu:
     *   - en az 3 thread
     *   - her thread icin gecerli/tanimli tampon referanslari
     *   - her thread icin bir zamanlama (interval_ms) satiri
     *   - her tampon kapasitesi >= 1
     */

    return STATUS_OK;
}

void config_print(const system_config_t *config, FILE *out)
{
    (void)config;

    if (out != NULL) {
        fprintf(out, "[config_print] TODO(Muhammed Aziz): henuz uygulanmadi.\n");
    }
}

int config_find_buffer_index(const system_config_t *config, char buffer_name)
{
    if (config == NULL) {
        return -1;
    }

    for (int i = 0; i < config->buffer_count; i++) {
        if (config->buffers[i].name == buffer_name) {
            return i;
        }
    }

    return -1;
}
