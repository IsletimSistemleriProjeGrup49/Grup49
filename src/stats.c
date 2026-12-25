/*
 * stats.c
 * ----------------------------------------------------------------------
 * Sorumlu: Suat Yikit (B251208011)
 * Gercek gerceklesim TODO olarak birakilmistir; bkz. stats.h.
 * ----------------------------------------------------------------------
 */

#include "stats.h"
#include "common/utils.h"

#include <string.h>

status_t stats_init(stats_t *stats)
{
    if (stats == NULL) {
        return STATUS_INVALID_ARG;
    }
    memset(stats, 0, sizeof(*stats));
    stats->start_time_ms = current_time_ms();

    /* TODO(Suat): pthread_mutex_init(&stats->lock, NULL) yap. */

    return STATUS_OK;
}

void stats_destroy(stats_t *stats)
{
    (void)stats;

    /* TODO(Suat): pthread_mutex_destroy(&stats->lock) yap. */
}

void stats_record_produce(stats_t *stats)
{
    (void)stats;

    /* TODO(Suat): mutex ile koruyarak stats->total_produced++ yap. */
}

void stats_record_consume(stats_t *stats)
{
    (void)stats;

    /* TODO(Suat): mutex ile koruyarak stats->total_consumed++ yap. */
}

void stats_record_wait_time(stats_t *stats, double wait_ms)
{
    (void)stats;
    (void)wait_ms;

    /* TODO(Suat): total_wait_time_ms += wait_ms; wait_samples++; */
}

void stats_record_block_time(stats_t *stats, double block_ms)
{
    (void)stats;
    (void)block_ms;

    /* TODO(Suat): total_block_time_ms += block_ms; block_samples++; */
}

void stats_record_deadlock(stats_t *stats)
{
    (void)stats;

    /* TODO(Suat): mutex ile koruyarak stats->deadlock_count++ yap. */
}

double stats_get_throughput(stats_t *stats)
{
    (void)stats;

    /* TODO(Suat): (total_consumed) / (gecen_sure_saniye) hesapla;
     * gecen_sure_saniye <= 0 ise 0.0 don. */

    return 0.0;
}

double stats_get_avg_wait_time_ms(stats_t *stats)
{
    (void)stats;

    /* TODO(Suat): wait_samples == 0 ise 0.0, degilse
     * total_wait_time_ms / wait_samples don. */

    return 0.0;
}

void stats_print_report(stats_t *stats, FILE *out)
{
    (void)stats;

    if (out != NULL) {
        fprintf(out, "[stats_print_report] TODO(Suat): henuz uygulanmadi.\n");
    }
}
