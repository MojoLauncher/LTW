/**
 * Created by: artDev
 * Copyright (c) 2025 artDev, SerpentSpirale, CADIndie.
 * For use under LGPL-3.0
 */

#include "stats.h"
#include "env.h"
#include "telemetry_writer.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdatomic.h>
#include <stdlib.h>

#define STATS_DEFAULT_WINDOW_NS 5000000000LL

static bool stats_enabled;
static atomic_ullong stats_draws;
static atomic_ullong stats_uploads;
static atomic_ullong stats_upload_bytes;
static atomic_ullong stats_ring_allocs;
static atomic_ullong stats_ring_waits;
static atomic_ullong stats_ring_fallbacks;
static atomic_ullong stats_texcache_hits;
static atomic_ullong stats_texcache_misses;
static atomic_ullong stats_drawbuffers_saved;
static atomic_ullong stats_gl_errors;
static atomic_ullong stats_shader_compiles;
static atomic_ullong stats_shader_compile_ns;
static GLenum stats_gl_error_last;
static int64_t stats_window_ns = STATS_DEFAULT_WINDOW_NS;
static int64_t stats_window_start;
static int64_t stats_last_frame;
static uint64_t stats_frames;
static int64_t stats_frame_ns_total;
static int64_t stats_frame_ns_min;
static int64_t stats_frame_ns_max;
static bool glerror_watch;

static int64_t stats_env_seconds(const char* name, int64_t default_seconds) {
    const char* value = getenv(name);
    if(value == NULL || *value == 0) return default_seconds;
    char* end = NULL;
    long parsed = strtol(value, &end, 10);
    if(end == value || parsed < 1 || parsed > 3600) return default_seconds;
    return (int64_t) parsed;
}

__attribute__((constructor)) static void stats_init_env() {
    stats_enabled = env_istrue("LTW_STATS");
    glerror_watch = env_istrue("LTW_GLERROR_WATCH");
    if(stats_enabled) {
        stats_window_ns = stats_env_seconds("LTW_STATS_INTERVAL", 5) * 1000000000LL;
        printf("LTW stats: enabled, printing a summary every %lld seconds\n", (long long) (stats_window_ns / 1000000000LL));
    }
    if(glerror_watch) printf("LTW glerror watch: enabled\n");
}

bool ltw_stats_enabled(void) {
    return stats_enabled;
}

bool ltw_glerror_watch(void) {
    return glerror_watch;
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

void ltw_stats_count_ring_alloc(void) {
    if(stats_enabled) stats_ring_allocs++;
}

void ltw_stats_count_ring_wait(void) {
    if(stats_enabled) stats_ring_waits++;
}

void ltw_stats_count_ring_fallback(void) {
    if(stats_enabled) stats_ring_fallbacks++;
}

void ltw_stats_count_texcache_hit(void) {
    if(stats_enabled) stats_texcache_hits++;
}

void ltw_stats_count_texcache_miss(void) {
    if(stats_enabled) stats_texcache_misses++;
}

void ltw_stats_count_drawbuffers_saved(void) {
    if(stats_enabled) stats_drawbuffers_saved++;
}

void ltw_stats_gl_error(GLenum err) {
    if(!glerror_watch) return;
    stats_gl_errors++;
    stats_gl_error_last = err;
}

void ltw_stats_count_shader_compile(int64_t ns) {
    if(!stats_enabled && !ltw_telemetry_active()) return;
    if(ns <= 0) return;
    stats_shader_compiles++;
    stats_shader_compile_ns += (uint64_t) ns;
}

void ltw_stats_fill_counters(telemetry_counters_t *out) {
    memset(out, 0, sizeof(*out));
    out->draw_calls = stats_draws;
    out->shader_compiles = stats_shader_compiles;
    out->shader_compile_us = stats_shader_compile_ns / 1000;
    out->uploads = stats_uploads;
    out->upload_bytes = stats_upload_bytes;
    out->texcache_hits = stats_texcache_hits;
    out->texcache_misses = stats_texcache_misses;
    out->drawbuffers_saved = stats_drawbuffers_saved;
    out->gl_errors = stats_gl_errors;
    out->ring_waits = stats_ring_waits;
    out->ring_fallbacks = stats_ring_fallbacks;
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
        if(dt > 0 && dt < 1000000000LL) {
            stats_frame_ns_total += dt;
            if(stats_frame_ns_min == 0 || dt < stats_frame_ns_min) stats_frame_ns_min = dt;
            if(dt > stats_frame_ns_max) stats_frame_ns_max = dt;
        }
    }
    stats_last_frame = now;
    if(stats_window_start == 0) stats_window_start = now;
    stats_frames++;

    int64_t window = now - stats_window_start;
    if(window >= stats_window_ns) {
        double fps = stats_frames > 0 ? (double) stats_frames * 1000000000.0 / (double) window : 0.0;
        double avg_frame_ms = stats_frames > 1 ? (double) stats_frame_ns_total / (double) (stats_frames - 1) / 1000000.0 : 0.0;
        double min_frame_ms = stats_frame_ns_min > 0 ? (double) stats_frame_ns_min / 1000000.0 : 0.0;
        double max_frame_ms = (double) stats_frame_ns_max / 1000000.0;
        unsigned long long draws = atomic_exchange(&stats_draws, 0ULL);
        unsigned long long uploads = atomic_exchange(&stats_uploads, 0ULL);
        unsigned long long upload_bytes = atomic_exchange(&stats_upload_bytes, 0ULL);
        unsigned long long ring_allocs = atomic_exchange(&stats_ring_allocs, 0ULL);
        unsigned long long ring_waits = atomic_exchange(&stats_ring_waits, 0ULL);
        unsigned long long ring_fallbacks = atomic_exchange(&stats_ring_fallbacks, 0ULL);
        unsigned long long texcache_hits = atomic_exchange(&stats_texcache_hits, 0ULL);
        unsigned long long texcache_misses = atomic_exchange(&stats_texcache_misses, 0ULL);
        unsigned long long drawbuffers_saved = atomic_exchange(&stats_drawbuffers_saved, 0ULL);
        unsigned long long gl_errors = atomic_exchange(&stats_gl_errors, 0ULL);
        GLenum gl_error_last = stats_gl_error_last;
        printf("LTW stats: %.1f fps, frame min/avg/max %.2f/%.2f/%.2f ms, %llu draws, ring %llu allocs (%llu waits, %llu fallback), texcache %llu hits/%llu misses, drawbuffers skipped %llu, %llu tex uploads (%.1f MB), GLerr %llu last=0x%x\n",
               fps, min_frame_ms, avg_frame_ms, max_frame_ms, draws,
               ring_allocs, ring_waits, ring_fallbacks,
               texcache_hits, texcache_misses, drawbuffers_saved,
               uploads, (double) upload_bytes / (1024.0 * 1024.0),
               gl_errors, (unsigned) gl_error_last);
        stats_window_start = now;
        stats_frames = 0;
        stats_frame_ns_total = 0;
        stats_frame_ns_min = 0;
        stats_frame_ns_max = 0;
    }
}
