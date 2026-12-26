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

#include <stdarg.h>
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
        mon->wait_id[t]++; /* yeni bekleme -> yeni kimlik */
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

/* append_text: 'out' sonuna bicimli metin ekler; tasarsa guvenle kirpar. */
static void append_text(char *out, size_t size, const char *fmt, ...)
{
    size_t used = strlen(out);
    va_list args;
    va_start(args, fmt);
    vsnprintf(out + used, size - used, fmt, args);
    va_end(args);
}

/* describe_cycle:
 *   Donguyu ("C3 bekliyor: B (elinde: A), ...") ve dongudeki kaynaklari
 *   bekleyen DIGER bloke thread'leri (kaynak cekismesi) metne doker.
 *   ONKOSUL: mon->lock tutuluyor olmalidir. */
static void describe_cycle(const deadlock_monitor_t *mon, const int *cycle, int len,
                           char *out, size_t size)
{
    bool in_cycle[MAX_THREADS] = { false };

    out[0] = '\0';
    for (int i = 0; i < len; i++) {
        /* Bir thread'in elindeki kaynak, dongude ondan ONCEKI thread'in
         * bekledigi kaynaktir. */
        int held = mon->waiting_resource[cycle[(i + len - 1) % len]];
        in_cycle[cycle[i]] = true;
        append_text(out, size, "%s%s bekliyor: %c (elinde: %c)", (i > 0) ? ", " : "",
                    mon->thread_ids[cycle[i]],
                    mon->resource_names[mon->waiting_resource[cycle[i]]],
                    mon->resource_names[held]);
    }

    append_text(out, size, " | Kaynak cekismesi:");
    for (int i = 0; i < len; i++) {
        int res = mon->waiting_resource[cycle[i]];
        int others = 0;
        append_text(out, size, "%s %c icin bekleyen diger thread'ler:",
                    (i > 0) ? ";" : "", mon->resource_names[res]);
        for (int t = 0; t < mon->thread_count; t++) {
            if (!in_cycle[t] && mon->waiting_resource[t] == res) {
                append_text(out, size, " %s", mon->thread_ids[t]);
                others++;
            }
        }
        if (others == 0) {
            append_text(out, size, " yok");
        }
    }
}

bool deadlock_check_cycle(deadlock_monitor_t *mon, logger_t *logger)
{
    if (mon == NULL) {
        return false;
    }

    bool found_new = false;
    char detail[900]; /* logger.c'deki 1024 baytlik mesaj sinirina sigar */

    pthread_mutex_lock(&mon->lock);

    bool visited[MAX_THREADS] = { false };

    for (int start = 0; start < mon->thread_count && !found_new; start++) {
        int position[MAX_THREADS]; /* thread'in bu patikadaki sirasi */
        int path[MAX_THREADS];
        int path_len = 0;
        int current = start;

        for (int i = 0; i < MAX_THREADS; i++) {
            position[i] = -1;
        }

        /* bekleyen thread -> bekledigi kaynak -> kaynagin sahibi zinciri */
        while (current >= 0 && !visited[current] && mon->waiting_resource[current] >= 0) {
            visited[current] = true;
            position[current] = path_len;
            path[path_len++] = current;
            current = mon->resource_holder[mon->waiting_resource[current]];
        }

        if (current < 0 || position[current] < 0) {
            continue; /* zincir bu patikadaki bir thread'e geri donmedi */
        }

        /* Dongu: 'current'in ilk gorundugu noktadan patikanin sonuna kadar. */
        const int *cycle = &path[position[current]];
        int cycle_len = path_len - position[current];

        /* Tum uyelerin beklemesi daha once raporlananla ayniysa bu, HALA
         * suren eski kilitlenmedir; tekrar sayilmaz. */
        for (int i = 0; i < cycle_len; i++) {
            if (mon->reported_wait_id[cycle[i]] != mon->wait_id[cycle[i]]) {
                found_new = true;
            }
        }
        if (found_new) {
            for (int i = 0; i < cycle_len; i++) {
                mon->reported_wait_id[cycle[i]] = mon->wait_id[cycle[i]];
            }
            describe_cycle(mon, cycle, cycle_len, detail, sizeof(detail));
        }
    }

    pthread_mutex_unlock(&mon->lock);

    if (found_new && logger != NULL) {
        logger_log_deadlock(logger, detail);
    }

    return found_new;
}

void *deadlock_monitor_thread_main(void *arg)
{
    deadlock_monitor_args_t *args = (deadlock_monitor_args_t *)arg;
    if (args == NULL) {
        return NULL;
    }

    while (!is_shutdown_requested()) {
        /* Her YENI (daha once raporlanmamis) dongu tam bir kez sayilir. */
        while (deadlock_check_cycle(args->monitor, args->logger)) {
            stats_record_deadlock(args->stats);
        }
        sleep_ms(args->check_interval_ms);
    }

    /* Son kontrol: son yoklama ile sonlandirma istegi ARASINDA olusan bir
     * kilitlenme de raporlansin (kilit zaman asimi kontrol araligindan uzun
     * oldugu icin boyle bir dongu su an hala gozlemlenebilir). */
    while (deadlock_check_cycle(args->monitor, args->logger)) {
        stats_record_deadlock(args->stats);
    }

    return NULL;
}
