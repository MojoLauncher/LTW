/**
 * Created by: artDev
 * Copyright (c) 2025 artDev, SerpentSpirale, CADIndie.
 * For use under LGPL-3.0
 */

#include "stats.h"
#include "env.h"
#include <stdio.h>
#include <time.h>
#include <stdatomic.h>

#define STATS_WINDOW_NS 5000000000LL

static bool stats_enabled;
static atomic_ullong stats_draws;
static atomic_ullong stats_uploads;
static atomic_ullong stats_upload_bytes;
static int64_t stats_window_start;
static int64_t stats_last_frame;
static uint64_t stats_frames;
static int64_t stats_frame_ns_total;

__attribute__((constructor)) static void stats_init_env() {
    stats_enabled = env_istrue("LTW_STATS");
    if(stats_enabled) printf("LTW stats: enabled, printing a summary every %lld seconds\n", STATS_WINDOW_NS / 1000000000LL);
}

bool ltw_stats_enabled(void) {
    return stats_enabled;
}

void ltw_stats_count_draw(GLsizei draws) {
    if(stats_enabled && draws > 0) stats_draws += draws;
}

void ltw_stats_count_upload(int64_t bytes) {
    if(stats_enabled && bytes > 0) {
        stats_uploads++;
        stats_upload_bytes += bytes;
    }
}

static int64_t stats_now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t) ts.tv_sec * 1000000000LL + ts.tv_nsec;
}

void ltw_stats_frame(void) {
    if(!stats_enabled) return;
    int64_t now = stats_now_ns();
    if(stats_last_frame != 0) {
        int64_t dt = now - stats_last_frame;
        if(dt > 0 && dt < 1000000000LL) stats_frame_ns_total += dt;
    }
    stats_last_frame = now;
    if(stats_window_start == 0) stats_window_start = now;
    stats_frames++;

    int64_t window = now - stats_window_start;
    if(window >= STATS_WINDOW_NS) {
        double fps = stats_frames > 0 ? (double) stats_frames * 1000000000.0 / (double) window : 0.0;
        double avg_frame_ms = stats_frames > 1 ? (double) stats_frame_ns_total / (double) (stats_frames - 1) / 1000000.0 : 0.0;
        unsigned long long draws = atomic_exchange(&stats_draws, 0ULL);
        unsigned long long uploads = atomic_exchange(&stats_uploads, 0ULL);
        unsigned long long upload_bytes = atomic_exchange(&stats_upload_bytes, 0ULL);
        printf("LTW stats: %.1f fps, avg frame %.2f ms, %llu LTW draw calls, %llu texture uploads (%.1f MB)\n",
               fps, avg_frame_ms, draws, uploads, (double) upload_bytes / (1024.0 * 1024.0));
        stats_window_start = now;
        stats_frames = 0;
        stats_frame_ns_total = 0;
    }
}
