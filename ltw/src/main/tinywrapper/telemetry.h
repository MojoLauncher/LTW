/**
 * Created by: artDev
 * Copyright (c) 2025 artDev, SerpentSpirale, CADIndie.
 * For use under LGPL-3.0
 */

#ifndef LTW_TELEMETRY_H
#define LTW_TELEMETRY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "libraryinternal.h"

#define LTW_TELEMETRY_RING_FRAMES 1024
#define LTW_TELEMETRY_MAX_EVENTS 64
#define LTW_TELEMETRY_JSON_SIZE 16384

enum {
    LTW_EVENT_SHADER_COMPILE_SLOW = 1,
    LTW_EVENT_GL_ERROR = 2,
    LTW_EVENT_RING_FALLBACK = 3,
    LTW_EVENT_RING_WAIT = 4
};

typedef struct {
    uint64_t timestamp_us;
    uint8_t type;
    uint32_t value;
} telemetry_event_t;

typedef struct {
    uint64_t draw_calls;
    uint64_t shader_compiles;
    uint64_t shader_compile_us;
    uint64_t uploads;
    uint64_t upload_bytes;
    uint64_t texcache_hits;
    uint64_t texcache_misses;
    uint64_t drawbuffers_saved;
    uint64_t gl_errors;
    uint64_t ring_waits;
    uint64_t ring_fallbacks;
    uint64_t gpu_us_total;
} telemetry_counters_t;

typedef struct {
    uint32_t frames;
    double avg_fps;
    double fps_p1;
    double fps_p01;
    double jitter_pct;
    double spike_pct;
    double stability;
    uint32_t median_us;
    uint32_t max_us;
    double self_overhead_ns_per_frame;
} telemetry_summary_t;

typedef struct {
    uint32_t frame_us[LTW_TELEMETRY_RING_FRAMES];
    uint32_t head;
    uint32_t count;
    uint64_t frames_recorded;
    uint64_t self_overhead_ns;
    telemetry_event_t events[LTW_TELEMETRY_MAX_EVENTS];
    uint32_t ev_head;
    uint32_t ev_count;
} ltw_telemetry_t;

INTERNAL ltw_telemetry_t* ltw_telemetry(void);
INTERNAL void ltw_telemetry_reset(void);
INTERNAL void ltw_telemetry_record_frame(uint32_t frame_us);
INTERNAL void ltw_telemetry_add_event(uint8_t type, uint32_t value);
INTERNAL void ltw_telemetry_add_self_overhead(uint32_t ns);
INTERNAL void ltw_telemetry_snapshot(telemetry_summary_t *out);
INTERNAL const char* ltw_telemetry_bottleneck(const telemetry_counters_t *delta, uint64_t wall_ms);
INTERNAL size_t ltw_telemetry_build_json(const ltw_telemetry_t *t, const telemetry_counters_t *counters,
                                         const telemetry_summary_t *summary, uint64_t wall_ms,
                                         const char *bottleneck, uint64_t now_us,
                                         char *buf, size_t size);

#endif //LTW_TELEMETRY_H
