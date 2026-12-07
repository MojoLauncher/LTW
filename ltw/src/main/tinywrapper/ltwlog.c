/**
 * Created by: artDev
 * Copyright (c) 2025 artDev, SerpentSpirale, CADIndie.
 * For use under LGPL-3.0
 */

#include "ltwlog.h"
#include "config.h"
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#define LTW_LOG_ROTATE_SIZE (1024L * 1024L)
#define LTW_LOG_MAX_FILES 3
#define LTW_LOG_MAX_TOTAL (5L * 1024L * 1024L)

static bool log_opened;
static char log_opened_for[512];

static long file_size(const char *path) {
    struct stat st;
    if(stat(path, &st) != 0) return -1;
    return (long) st.st_size;
}

static void log_dir(const char *base, char *buf, size_t size) {
    snprintf(buf, size, "%s/logs", base);
}

static void rotate_logs(const char *base) {
    char dir[512];
    log_dir(base, dir, sizeof(dir));
    char path[560], path2[560];
    snprintf(path, sizeof(path), "%s/ltw.log.2", dir);
    unlink(path);
    snprintf(path, sizeof(path), "%s/ltw.log.1", dir);
    snprintf(path2, sizeof(path2), "%s/ltw.log.2", dir);
    rename(path, path2);
    snprintf(path, sizeof(path), "%s/ltw.log", dir);
    snprintf(path2, sizeof(path2), "%s/ltw.log.1", dir);
    rename(path, path2);
    (void) file_size;
}

static void enforce_caps(const char *base) {
    char dir[512];
    log_dir(base, dir, sizeof(dir));
    long total = 0;
    for(int i = LTW_LOG_MAX_FILES; i <= 9; i++) {
        char path[560];
        snprintf(path, sizeof(path), "%s/ltw.log.%d", dir, i);
        unlink(path);
    }
    for(int i = 0; i < LTW_LOG_MAX_FILES; i++) {
        char path[560];
        if(i == 0) {
            snprintf(path, sizeof(path), "%s/ltw.log", dir);
        } else {
            snprintf(path, sizeof(path), "%s/ltw.log.%d", dir, i);
        }
        long size = file_size(path);
        if(size > 0) total += size;
    }
    for(int i = LTW_LOG_MAX_FILES - 1; i >= 1 && total > LTW_LOG_MAX_TOTAL; i--) {
        char path[560];
        snprintf(path, sizeof(path), "%s/ltw.log.%d", dir, i);
        long size = file_size(path);
        if(size > 0) {
            unlink(path);
            total -= size;
        }
    }
}

static void log_open_locked(void) {
    const char *base = ltw_base_dir();
    if(log_opened && strcmp(log_opened_for, base) == 0) return;
    log_opened = true;
    snprintf(log_opened_for, sizeof(log_opened_for), "%s", base);
    char dir[512];
    log_dir(base, dir, sizeof(dir));
    mkdir(base, 0755);
    mkdir(dir, 0755);
    char path[560];
    snprintf(path, sizeof(path), "%s/ltw.log", dir);
    if(file_size(path) > LTW_LOG_ROTATE_SIZE) rotate_logs(base);
    enforce_caps(base);
}

void ltw_log_printf(const char *fmt, ...) {
    log_open_locked();
    const char *base = ltw_base_dir();
    char path[560];
    snprintf(path, sizeof(path), "%s/logs/ltw.log", base);
    FILE *f = fopen(path, "a");
    va_list ap;
    va_start(ap, fmt);
    if(f != NULL) {
        time_t now = time(NULL);
        struct tm tm_now;
        localtime_r(&now, &tm_now);
        char stamp[32];
        strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", &tm_now);
        fprintf(f, "[%s] ", stamp);
        vfprintf(f, fmt, ap);
        fclose(f);
    }
    vprintf(fmt, ap);
    va_end(ap);
}

static void probe_reason(int err, char *buf, size_t size) {
    if(err == EACCES) snprintf(buf, size, "thieu quyen ghi (EACCES)");
    else if(err == EPERM) snprintf(buf, size, "bi chan quyen (EPERM)");
    else if(err == ENOENT) snprintf(buf, size, "duong dan khong ton tai (ENOENT)");
    else if(err == EROFS) snprintf(buf, size, "he thong tap tin chi doc (EROFS)");
    else snprintf(buf, size, "loi %d (%s)", err, strerror(err));
}

bool ltw_probe_writable(const char *dir, char *errbuf, size_t errbuf_size) {
    errbuf[0] = '\0';
    if(mkdir(dir, 0755) != 0 && errno != EEXIST) {
        probe_reason(errno, errbuf, errbuf_size);
        return false;
    }
    char path[560];
    snprintf(path, sizeof(path), "%s/.ltw-probe", dir);
    FILE *f = fopen(path, "w");
    if(f == NULL) {
        probe_reason(errno, errbuf, errbuf_size);
        return false;
    }
    fputs("ok", f);
    fclose(f);
    unlink(path);
    return true;
}
