/*
 * deadlock.c
 * ----------------------------------------------------------------------
 * Sorumlu: Ahmet Aziz Uyar (b241210023)
 * Gercek gerceklesim TODO olarak birakilmistir; bkz. deadlock.h.
 * ----------------------------------------------------------------------
 */

#include "deadlock.h"
#include "common/utils.h"

#include <string.h>

status_t deadlock_monitor_init(deadlock_monitor_t *mon)
{
    if (mon == NULL) {
        return STATUS_INVALID_ARG;
    }
    memset(mon, 0, sizeof(*mon));

    /* TODO(Ahmet): pthread_mutex_init(&mon->lock, NULL) yap; bekleme
     * grafiginin ic temsilini (matris/liste) ekleyip sifirla. */

    return STATUS_OK;
}

void deadlock_monitor_destroy(deadlock_monitor_t *mon)
{
    (void)mon;

    /* TODO(Ahmet): pthread_mutex_destroy(&mon->lock) yap. */
}

void deadlock_mark_waiting(deadlock_monitor_t *mon, const char *thread_id, char resource_name)
{
    (void)mon;
    (void)thread_id;
    (void)resource_name;

    /* TODO(Ahmet): waiting_for[thread][resource] = true; mutex ile koru. */
}

void deadlock_mark_acquired(deadlock_monitor_t *mon, const char *thread_id, char resource_name)
{
    (void)mon;
    (void)thread_id;
    (void)resource_name;

    /* TODO(Ahmet): waiting_for[thread][resource] = false;
     * held_by[thread][resource] = true; mutex ile koru. */
}

void deadlock_mark_released(deadlock_monitor_t *mon, const char *thread_id, char resource_name)
{
    (void)mon;
    (void)thread_id;
    (void)resource_name;

    /* TODO(Ahmet): held_by[thread][resource] = false; mutex ile koru. */
}

bool deadlock_check_cycle(deadlock_monitor_t *mon, logger_t *logger)
{
    (void)mon;
    (void)logger;

    /* TODO(Ahmet): Bekleme Grafiginde DFS tabanli dongu tespiti uygula;
     * dongu bulunursa logger_log_deadlock(logger, ...) cagir. */

    return false;
}

void *deadlock_monitor_thread_main(void *arg)
{
    deadlock_monitor_args_t *args = (deadlock_monitor_args_t *)arg;
    (void)args;

    /* TODO(Ahmet):
     * while (!is_shutdown_requested()) {
     *     if (deadlock_check_cycle(args->monitor, args->logger)) {
     *         stats_record_deadlock(args->stats);
     *     }
     *     sleep_ms(args->check_interval_ms);
     * }
     */

    return NULL;
}
