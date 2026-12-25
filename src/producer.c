/*
 * producer.c
 * ----------------------------------------------------------------------
 * Sorumlu: Ahmet Aziz Uyar (b241210023)
 * Gercek gerceklesim TODO olarak birakilmistir; bkz. producer.h.
 * ----------------------------------------------------------------------
 */

#include "producer.h"
#include "buffer.h"
#include "deadlock.h"
#include "logger.h"
#include "stats.h"
#include "common/utils.h"

void *producer_thread_main(void *arg)
{
    thread_context_t *ctx = (thread_context_t *)arg;
    (void)ctx;

    /* TODO(Ahmet): bkz. producer.h'deki beklenen davranis. */

    return NULL;
}
