/*
 * common/utils.c
 * ----------------------------------------------------------------------
 * common/utils.h icinde tanimlanan, projeye ozgu olmayan ortak yardimci
 * fonksiyonlarin gerceklenmesi. Bu dosya TODO ICERMEZ; tum ekip bu
 * fonksiyonlari oldugu gibi kullanir.
 * ----------------------------------------------------------------------
 */

#include "utils.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

/* Program genelinde PAYLASILAN tek sonlandirma bayragi.
 * sig_atomic_t: sinyal isleyicisi (signal handler) icinden de guvenle
 * yazilabilen tek tip oldugu icin secildi (SIGINT destegi, main.c). */
static volatile sig_atomic_t g_shutdown_requested = 0;

long current_time_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long)ts.tv_sec * 1000L + ts.tv_nsec / 1000000L;
}

void current_wall_clock_string(char *out_buffer, size_t out_buffer_len)
{
    if (out_buffer == NULL || out_buffer_len == 0) {
        return;
    }

    struct timespec ts;
    struct tm tm_info;

    clock_gettime(CLOCK_REALTIME, &ts);
#if defined(_WIN32)
    /* Hedef platform Linux/POSIX'tir (bkz. odev gereksinimleri); bu dal
     * sadece gelistiricilerin Windows uzerinde (MSYS2/MinGW) yerel
     * derleme/test yapabilmesi icin eklenmistir. */
    localtime_s(&tm_info, &ts.tv_sec);
#else
    localtime_r(&ts.tv_sec, &tm_info);
#endif

    size_t written = strftime(out_buffer, out_buffer_len, "%H:%M:%S", &tm_info);
    if (written > 0 && out_buffer_len - written > 5) {
        snprintf(out_buffer + written, out_buffer_len - written,
                 ".%03ld", ts.tv_nsec / 1000000L);
    }
}

void sleep_ms(int milliseconds)
{
    if (milliseconds < 0) {
        return;
    }

    struct timespec ts;
    ts.tv_sec = milliseconds / 1000;
    ts.tv_nsec = (long)(milliseconds % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

void trim_whitespace(char *line)
{
    if (line == NULL) {
        return;
    }

    size_t len = strlen(line);
    while (len > 0 && isspace((unsigned char)line[len - 1])) {
        line[--len] = '\0';
    }

    size_t start = 0;
    while (line[start] != '\0' && isspace((unsigned char)line[start])) {
        start++;
    }
    if (start > 0) {
        memmove(line, line + start, len - start + 1);
    }
}

bool is_blank_or_comment_line(const char *line)
{
    if (line == NULL) {
        return true;
    }

    while (*line != '\0' && isspace((unsigned char)*line)) {
        line++;
    }

    if (*line == '\0') {
        return true;
    }
    if (line[0] == '#') {
        return true;
    }
    if (line[0] == '/' && line[1] == '/') {
        return true;
    }
    return false;
}

void request_shutdown(void)
{
    /* "volatile" tek basina thread'ler arasi veri yarisini onlemez; atomik
     * yazma hem bunu saglar hem de sinyal isleyicisinden guvenle cagrilir. */
    __atomic_store_n(&g_shutdown_requested, 1, __ATOMIC_SEQ_CST);
}

bool is_shutdown_requested(void)
{
    return __atomic_load_n(&g_shutdown_requested, __ATOMIC_SEQ_CST) != 0;
}

volatile sig_atomic_t *get_shutdown_flag_ptr(void)
{
    return &g_shutdown_requested;
}
