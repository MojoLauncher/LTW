/**
 * Created by: artDev
 * Copyright (c) 2025 artDev, SerpentSpirale, CADIndie.
 * For use under LGPL-3.0
 */

#ifndef LTW_STATS_H
#define LTW_STATS_H

#include <stdbool.h>
#include <stdint.h>
#include <GLES3/gl3.h>
#include "libraryinternal.h"
#include "telemetry.h"

INTERNAL bool ltw_stats_enabled(void);
INTERNAL void ltw_stats_frame(void);
INTERNAL void ltw_stats_count_draw(GLsizei draws);
INTERNAL void ltw_stats_count_upload(int64_t bytes);
INTERNAL void ltw_stats_count_ring_alloc(void);
INTERNAL void ltw_stats_count_ring_wait(void);
INTERNAL void ltw_stats_count_ring_fallback(void);
INTERNAL void ltw_stats_count_texcache_hit(void);
INTERNAL void ltw_stats_count_texcache_miss(void);
INTERNAL void ltw_stats_count_drawbuffers_saved(void);
INTERNAL bool ltw_glerror_watch(void);
INTERNAL void ltw_stats_gl_error(GLenum err);
INTERNAL void ltw_stats_count_shader_compile(int64_t ns);
INTERNAL void ltw_stats_fill_counters(telemetry_counters_t *out);

#endif //LTW_STATS_H
