/*
 * buffer.c
 * ----------------------------------------------------------------------
 * Sorumlu: Ahmet Aziz Uyar (b241210023)
 * Paylasilan sinirli tampon (bounded buffer) gerceklenimi; bkz. buffer.h.
 * ----------------------------------------------------------------------
 */

#include "buffer.h"
#include "common/utils.h"

#include <stdlib.h>
#include <time.h>

status_t buffer_init(bounded_buffer_t *buf, char name, int capacity)
{
    if (buf == NULL || capacity <= 0) {
        return STATUS_INVALID_ARG;
    }

    buf->data = (int *)malloc((size_t)capacity * sizeof(int));
    if (buf->data == NULL) {
        return STATUS_ERROR;
    }

    buf->name = name;
    buf->capacity = capacity;
    buf->count = 0;
    buf->head = 0;
    buf->tail = 0;
    buf->total_produced = 0;
    buf->total_consumed = 0;

    if (pthread_mutex_init(&buf->lock, NULL) != 0) {
        free(buf->data);
        buf->data = NULL;
        return STATUS_ERROR;
    }

    if (pthread_cond_init(&buf->not_full, NULL) != 0) {
        pthread_mutex_destroy(&buf->lock);
        free(buf->data);
        buf->data = NULL;
        return STATUS_ERROR;
    }

    if (pthread_cond_init(&buf->not_empty, NULL) != 0) {
        pthread_cond_destroy(&buf->not_full);
        pthread_mutex_destroy(&buf->lock);
        free(buf->data);
        buf->data = NULL;
        return STATUS_ERROR;
    }

    return STATUS_OK;
}

void buffer_destroy(bounded_buffer_t *buf)
{
    if (buf == NULL) {
        return;
    }

    pthread_cond_destroy(&buf->not_empty);
    pthread_cond_destroy(&buf->not_full);
    pthread_mutex_destroy(&buf->lock);
    free(buf->data);
    buf->data = NULL;
}

status_t buffer_put(bounded_buffer_t *buf, int value)
{
    if (buf == NULL) {
        return STATUS_INVALID_ARG;
    }

    pthread_mutex_lock(&buf->lock);

    status_t rc = buffer_wait_not_full_locked(buf);
    if (rc == STATUS_OK) {
        buffer_try_insert_locked(buf, value); /* yer oldugu kesin */
    }
    /* Sonlandirma istegi geldiyse yeni veri EKLENMEZ. */
    pthread_mutex_unlock(&buf->lock);
    return rc;
}

status_t buffer_get(bounded_buffer_t *buf, int *out_value)
{
    if (buf == NULL || out_value == NULL) {
        return STATUS_INVALID_ARG;
    }

    pthread_mutex_lock(&buf->lock);

    status_t rc = buffer_wait_not_empty_locked(buf);
    if (rc == STATUS_OK) {
        buffer_try_remove_locked(buf, out_value); /* veri oldugu kesin */
    }
    pthread_mutex_unlock(&buf->lock);
    return rc;
}

bool buffer_is_full(bounded_buffer_t *buf)
{
    if (buf == NULL) {
        return false;
    }
    pthread_mutex_lock(&buf->lock);
    bool full = (buf->count == buf->capacity);
    pthread_mutex_unlock(&buf->lock);
    return full;
}

bool buffer_is_empty(bounded_buffer_t *buf)
{
    if (buf == NULL) {
        return true;
    }
    pthread_mutex_lock(&buf->lock);
    bool empty = (buf->count == 0);
    pthread_mutex_unlock(&buf->lock);
    return empty;
}

void buffer_shutdown_wake_all(bounded_buffer_t *buf)
{
    if (buf == NULL) {
        return;
    }
    pthread_mutex_lock(&buf->lock);
    pthread_cond_broadcast(&buf->not_full);
    pthread_cond_broadcast(&buf->not_empty);
    pthread_mutex_unlock(&buf->lock);
}

/* ------------------------------------------------------------------ */
/* Ozel amacli: dogrudan kilit erisimi (producer.c/consumer.c icin)     */
/* ------------------------------------------------------------------ */

status_t buffer_lock(bounded_buffer_t *buf)
{
    if (buf == NULL) {
        return STATUS_INVALID_ARG;
    }
    return (pthread_mutex_lock(&buf->lock) == 0) ? STATUS_OK : STATUS_ERROR;
}

status_t buffer_timed_lock(bounded_buffer_t *buf, int timeout_ms)
{
    if (buf == NULL) {
        return STATUS_INVALID_ARG;
    }

    struct timespec deadline;
    clock_gettime(CLOCK_REALTIME, &deadline);
    deadline.tv_sec += timeout_ms / 1000;
    deadline.tv_nsec += (long)(timeout_ms % 1000) * 1000000L;
    if (deadline.tv_nsec >= 1000000000L) {
        deadline.tv_nsec -= 1000000000L;
        deadline.tv_sec += 1;
    }

    /* Donus degeri KASITLI olarak tek bir basari/basarisizlik koduna
     * indirgenmistir (zaman asimi mi, baska bir hata mi onemli degildir);
     * her iki durumda da cagiran (consumer.c) AYNI sekilde geri cekilip
     * tekrar deneme yapar (bkz. buffer.h aciklamasi). */
    return (pthread_mutex_timedlock(&buf->lock, &deadline) == 0) ? STATUS_OK : STATUS_ERROR;
}

void buffer_unlock(bounded_buffer_t *buf)
{
    if (buf == NULL) {
        return;
    }
    pthread_mutex_unlock(&buf->lock);
}

bool buffer_try_remove_locked(bounded_buffer_t *buf, int *out_value)
{
    if (buf == NULL || out_value == NULL || buf->count == 0) {
        return false;
    }

    *out_value = buf->data[buf->head];
    buf->head = (buf->head + 1) % buf->capacity;
    buf->count--;
    buf->total_consumed++;

    /* Eleman sayisi azaldigi icin bir yer acildi: buffer_put icinde
     * cond_wait ile bekleyen (bu tamponu normal yoldan kullanan) bir
     * uretici varsa uyandirilmalidir. */
    pthread_cond_signal(&buf->not_full);
    return true;
}

bool buffer_try_insert_locked(bounded_buffer_t *buf, int value)
{
    if (buf == NULL || buf->count == buf->capacity) {
        return false;
    }

    buf->data[buf->tail] = value;
    buf->tail = (buf->tail + 1) % buf->capacity;
    buf->count++;
    buf->total_produced++;

    pthread_cond_signal(&buf->not_empty);
    return true;
}

bool buffer_is_full_locked(const bounded_buffer_t *buf)
{
    return buf != NULL && buf->count == buf->capacity;
}

bool buffer_is_empty_locked(const bounded_buffer_t *buf)
{
    return buf == NULL || buf->count == 0;
}

status_t buffer_wait_not_full_locked(bounded_buffer_t *buf)
{
    if (buf == NULL) {
        return STATUS_INVALID_ARG;
    }
    /* Spurious wakeup'lara karsi dayanikli olmak icin "while" ile beklenir
     * (if degil). Sonlandirma istegi geldiginde dongu kirilir. */
    while (buf->count == buf->capacity && !is_shutdown_requested()) {
        pthread_cond_wait(&buf->not_full, &buf->lock);
    }
    return is_shutdown_requested() ? STATUS_SHUTDOWN : STATUS_OK;
}

status_t buffer_wait_not_empty_locked(bounded_buffer_t *buf)
{
    if (buf == NULL) {
        return STATUS_INVALID_ARG;
    }
    while (buf->count == 0 && !is_shutdown_requested()) {
        pthread_cond_wait(&buf->not_empty, &buf->lock);
    }
    return is_shutdown_requested() ? STATUS_SHUTDOWN : STATUS_OK;
}
