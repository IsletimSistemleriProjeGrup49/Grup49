/*
 * consumer.c
 * ----------------------------------------------------------------------
 * Sorumlu: Ahmet Aziz Uyar (b241210023)
 * Gercek gerceklesim TODO olarak birakilmistir; bkz. consumer.h.
 * ----------------------------------------------------------------------
 */

#include "consumer.h"
#include "buffer.h"
#include "deadlock.h"
#include "logger.h"
#include "stats.h"
#include "common/utils.h"

void *consumer_thread_main(void *arg)
{
    thread_context_t *ctx = (thread_context_t *)arg;
    (void)ctx;

    /* TODO(Ahmet): ctx->config.role degerine gore dallan:
     *   THREAD_ROLE_CONSUMER            -> sadece tuketim dongusu
     *   THREAD_ROLE_CONSUMER_PRODUCER   -> tuketim + isleme + uretim
     * Detayli davranis ve kilit sirasi tasarim notu icin bkz. consumer.h */

    return NULL;
}
