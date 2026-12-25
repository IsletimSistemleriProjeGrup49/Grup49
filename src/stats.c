/*
* stats.c
* ----------------------------------------------------------------------
* Sorumlu: Suat Yikit (B251208011)
* Thread-safe performans istatistikleri modulu; bkz. stats.h.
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

if (pthread_mutex_init(&stats->lock, NULL) != 0) {
    return STATUS_ERROR;
}

return STATUS_OK;
}

void stats_destroy(stats_t *stats)
{
if (stats == NULL) {
    return;
}

pthread_mutex_destroy(&stats->lock);
}

void stats_record_produce(stats_t *stats)
{
if (stats == NULL) {
    return;
}

pthread_mutex_lock(&stats->lock);
stats->total_produced++;
pthread_mutex_unlock(&stats->lock);
}

void stats_record_consume(stats_t *stats)
{
if (stats == NULL) {
    return;
}

pthread_mutex_lock(&stats->lock);
stats->total_consumed++;
pthread_mutex_unlock(&stats->lock);
}

void stats_record_wait_time(stats_t *stats, double wait_ms)
{
if (stats == NULL || wait_ms < 0.0) {
    return;
}

pthread_mutex_lock(&stats->lock);
stats->total_wait_time_ms += wait_ms;
stats->wait_samples++;
pthread_mutex_unlock(&stats->lock);
}

void stats_record_block_time(stats_t *stats, double block_ms)
{
if (stats == NULL || block_ms < 0.0) {
    return;
}

pthread_mutex_lock(&stats->lock);
stats->total_block_time_ms += block_ms;
stats->block_samples++;
pthread_mutex_unlock(&stats->lock);
}

void stats_record_deadlock(stats_t *stats)
{
if (stats == NULL) {
    return;
}

pthread_mutex_lock(&stats->lock);
stats->deadlock_count++;
pthread_mutex_unlock(&stats->lock);
}

double stats_get_throughput(stats_t *stats)
{
if (stats == NULL) {
    return 0.0;
}

pthread_mutex_lock(&stats->lock);
long now_ms = current_time_ms();
double elapsed_sec = (double)(now_ms - stats->start_time_ms) / 1000.0;
double throughput = 0.0;
if (elapsed_sec > 0.0) {
    throughput = (double)stats->total_consumed / elapsed_sec;
}
pthread_mutex_unlock(&stats->lock);

return throughput;
}

double stats_get_avg_wait_time_ms(stats_t *stats)
{
if (stats == NULL) {
    return 0.0;
}

pthread_mutex_lock(&stats->lock);
double avg = 0.0;
if (stats->wait_samples > 0) {
    avg = stats->total_wait_time_ms / (double)stats->wait_samples;
}
pthread_mutex_unlock(&stats->lock);

return avg;
}

void stats_print_report(stats_t *stats, FILE *out)
{
if (stats == NULL || out == NULL) {
    return;
}

pthread_mutex_lock(&stats->lock);
long now_ms = current_time_ms();
double elapsed_sec = (double)(now_ms - stats->start_time_ms) / 1000.0;
double throughput = (elapsed_sec > 0.0) ? ((double)stats->total_consumed / elapsed_sec) : 0.0;
double avg_wait = (stats->wait_samples > 0)
                    ? (stats->total_wait_time_ms / (double)stats->wait_samples)
                    : 0.0;

long produced = stats->total_produced;
long consumed = stats->total_consumed;
double total_wait = stats->total_wait_time_ms;
long wait_samples = stats->wait_samples;
double total_block = stats->total_block_time_ms;
long block_samples = stats->block_samples;
long deadlocks = stats->deadlock_count;
pthread_mutex_unlock(&stats->lock);

fprintf(out, "\n================ PERFORMANS RAPORU ================\n");
fprintf(out, "Gecen Sure (sn)         : %.3f\n", elapsed_sec > 0.0 ? elapsed_sec : 0.0);
fprintf(out, "Toplam Uretilen         : %ld\n", produced);
fprintf(out, "Toplam Tuketilen        : %ld\n", consumed);
fprintf(out, "Verim (oge/sn)          : %.3f\n", throughput);
fprintf(out, "Ortalama Bekleme (ms)   : %.3f (%ld ornek)\n", avg_wait, wait_samples);
fprintf(out, "Kumulatif Bloke (ms)    : %.3f (%ld olay)\n", total_block, block_samples);
fprintf(out, "Kilitlenme Sayisi        : %ld\n", deadlocks);
fprintf(out, "==================================================\n");
fflush(out);
}
