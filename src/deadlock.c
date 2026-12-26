/*
 * deadlock.c
 * ----------------------------------------------------------------------
 * Sorumlu: Ahmet Aziz Uyar (b241210023)
 * Kilitlenme (deadlock) tespit ve izleme modulu; bkz. deadlock.h.
 *
 * Bekleme Grafigi (Wait-for Graph) basit bir "fonksiyonel grafik" olarak
 * tutulur: her thread en fazla BIR kaynagi bekler, her kaynagin en fazla
 * BIR sahibi vardir (bkz. deadlock.h struct aciklamasi). Dongu tespiti bu
 * yuzden O(thread_count) buyuklugunde bir patika (path) izleme islemidir.
 * ----------------------------------------------------------------------
 */

#include "deadlock.h"
#include "common/utils.h"

#include <string.h>

/* find_or_add_thread / find_or_add_resource:
 * Verilen kimligi daha once gormusse indeksini dondurur; gormemisse yeni
 * bir slot ayirip indeksini dondurur. ONKOSUL: mon->lock cagiran
 * tarafindan ZATEN tutuluyor olmalidir (bu fonksiyonlar kilitlemez). */
static int find_or_add_thread(deadlock_monitor_t *mon, const char *thread_id)
{
    for (int i = 0; i < mon->thread_count; i++) {
        if (strcmp(mon->thread_ids[i], thread_id) == 0) {
            return i;
        }
    }
    if (mon->thread_count >= MAX_THREADS) {
        return -1;
    }
    int idx = mon->thread_count++;
    strncpy(mon->thread_ids[idx], thread_id, MAX_THREAD_ID_LEN - 1);
    mon->thread_ids[idx][MAX_THREAD_ID_LEN - 1] = '\0';
    mon->waiting_resource[idx] = -1;
    return idx;
}

static int find_or_add_resource(deadlock_monitor_t *mon, char resource_name)
{
    for (int i = 0; i < mon->resource_count; i++) {
        if (mon->resource_names[i] == resource_name) {
            return i;
        }
    }
    if (mon->resource_count >= MAX_BUFFERS) {
        return -1;
    }
    int idx = mon->resource_count++;
    mon->resource_names[idx] = resource_name;
    mon->resource_holder[idx] = -1;
    return idx;
}

status_t deadlock_monitor_init(deadlock_monitor_t *mon)
{
    if (mon == NULL) {
        return STATUS_INVALID_ARG;
    }

    memset(mon, 0, sizeof(*mon));
    mon->thread_count = 0;
    mon->resource_count = 0;
    for (int i = 0; i < MAX_THREADS; i++) {
        mon->waiting_resource[i] = -1;
    }
    for (int i = 0; i < MAX_BUFFERS; i++) {
        mon->resource_holder[i] = -1;
    }

    if (pthread_mutex_init(&mon->lock, NULL) != 0) {
        return STATUS_ERROR;
    }

    return STATUS_OK;
}

void deadlock_monitor_destroy(deadlock_monitor_t *mon)
{
    if (mon == NULL) {
        return;
    }
    pthread_mutex_destroy(&mon->lock);
}

void deadlock_mark_waiting(deadlock_monitor_t *mon, const char *thread_id, char resource_name)
{
    if (mon == NULL || thread_id == NULL) {
        return;
    }

    pthread_mutex_lock(&mon->lock);
    int t = find_or_add_thread(mon, thread_id);
    int r = find_or_add_resource(mon, resource_name);
    if (t >= 0 && r >= 0) {
        mon->waiting_resource[t] = r;
    }
    pthread_mutex_unlock(&mon->lock);
}

void deadlock_mark_acquired(deadlock_monitor_t *mon, const char *thread_id, char resource_name)
{
    if (mon == NULL || thread_id == NULL) {
        return;
    }

    pthread_mutex_lock(&mon->lock);
    int t = find_or_add_thread(mon, thread_id);
    int r = find_or_add_resource(mon, resource_name);
    if (t >= 0 && r >= 0) {
        /* Artik bu kaynagi BEKLEMIYOR (hangi kaynak oldugu onemli degil;
         * bir thread ayni anda en fazla bir kaynak bekleyebilir), ELINDE
         * TUTUYOR. */
        mon->waiting_resource[t] = -1;
        mon->resource_holder[r] = t;
    }
    pthread_mutex_unlock(&mon->lock);
}

void deadlock_mark_released(deadlock_monitor_t *mon, const char *thread_id, char resource_name)
{
    if (mon == NULL || thread_id == NULL) {
        return;
    }

    pthread_mutex_lock(&mon->lock);
    int t = find_or_add_thread(mon, thread_id);
    int r = find_or_add_resource(mon, resource_name);
    if (t >= 0 && r >= 0 && mon->resource_holder[r] == t) {
        mon->resource_holder[r] = -1;
    }
    pthread_mutex_unlock(&mon->lock);
}

bool deadlock_check_cycle(deadlock_monitor_t *mon, logger_t *logger)
{
    if (mon == NULL) {
        return false;
    }

    bool found_cycle = false;
    char detail[512];
    detail[0] = '\0';

    pthread_mutex_lock(&mon->lock);

    bool visited[MAX_THREADS] = { false };

    for (int start = 0; start < mon->thread_count && !found_cycle; start++) {
        if (visited[start] || mon->waiting_resource[start] < 0) {
            continue;
        }

        bool in_path[MAX_THREADS] = { false };
        int path[MAX_THREADS];
        int path_len = 0;
        int current = start;

        while (current >= 0 && mon->waiting_resource[current] >= 0) {
            if (in_path[current]) {
                /* Dongu bulundu: path[] icinde 'current'in ILK gorundugu
                 * noktadan itibaren olan kisim dongunun kendisidir. */
                found_cycle = true;

                int cycle_start = 0;
                for (int i = 0; i < path_len; i++) {
                    if (path[i] == current) {
                        cycle_start = i;
                        break;
                    }
                }

                size_t offset = 0;
                for (int i = cycle_start; i < path_len && offset < sizeof(detail); i++) {
                    int th = path[i];
                    int res = mon->waiting_resource[th];
                    int holder = mon->resource_holder[res];
                    const char *holder_id = (holder >= 0) ? mon->thread_ids[holder] : "?";
                    int written = snprintf(detail + offset, sizeof(detail) - offset,
                                            "%s bekliyor: %c (elinde: %s)%s",
                                            mon->thread_ids[th], mon->resource_names[res],
                                            holder_id, (i + 1 < path_len) ? ", " : "");
                    if (written > 0) {
                        offset += (size_t)written;
                    }
                }
                break;
            }

            in_path[current] = true;
            visited[current] = true;
            path[path_len++] = current;

            int resource = mon->waiting_resource[current];
            current = mon->resource_holder[resource];
        }
    }

    pthread_mutex_unlock(&mon->lock);

    if (found_cycle && logger != NULL) {
        logger_log_deadlock(logger, detail);
    }

    return found_cycle;
}

void *deadlock_monitor_thread_main(void *arg)
{
    deadlock_monitor_args_t *args = (deadlock_monitor_args_t *)arg;
    if (args == NULL) {
        return NULL;
    }

    while (!is_shutdown_requested()) {
        if (deadlock_check_cycle(args->monitor, args->logger)) {
            stats_record_deadlock(args->stats);
        }
        sleep_ms(args->check_interval_ms);
    }

    return NULL;
}
