/*
 * buffer.c
 * ----------------------------------------------------------------------
 * Sorumlu: Ahmet Aziz Uyar (b241210023)
 * Gercek gerceklesim TODO olarak birakilmistir; bkz. buffer.h.
 * ----------------------------------------------------------------------
 */

#include "buffer.h"
#include "common/utils.h"

#include <stdlib.h>

status_t buffer_init(bounded_buffer_t *buf, char name, int capacity)
{
    (void)buf;
    (void)name;
    (void)capacity;

    /* TODO(Ahmet): Gercek ilklendirmeyi uygula (bkz. buffer.h). */

    return STATUS_OK;
}

void buffer_destroy(bounded_buffer_t *buf)
{
    (void)buf;

    /* TODO(Ahmet): malloc edilen data dizisini ve pthread kaynaklarini
     * serbest birak. */
}

status_t buffer_put(bounded_buffer_t *buf, int value)
{
    (void)buf;
    (void)value;

    /* TODO(Ahmet): bkz. buffer.h aciklamasi. */

    return STATUS_OK;
}

status_t buffer_get(bounded_buffer_t *buf, int *out_value)
{
    (void)buf;

    if (out_value != NULL) {
        *out_value = 0;
    }

    /* TODO(Ahmet): bkz. buffer.h aciklamasi. */

    return STATUS_OK;
}

bool buffer_is_full(bounded_buffer_t *buf)
{
    (void)buf;

    /* TODO(Ahmet) */

    return false;
}

bool buffer_is_empty(bounded_buffer_t *buf)
{
    (void)buf;

    /* TODO(Ahmet) */

    return true;
}

void buffer_shutdown_wake_all(bounded_buffer_t *buf)
{
    (void)buf;

    /* TODO(Ahmet): pthread_cond_broadcast(&buf->not_full) ve
     * pthread_cond_broadcast(&buf->not_empty) cagir. */
}
