#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "telemetry.h"

static int failures = 0;

#define CHECK(cond, msg)                                                       \
    do {                                                                       \
        if(!(cond)) {                                                          \
            printf("FAIL: %s (line %d)\n", msg, __LINE__);                     \
            failures++;                                                        \
        }                                                                      \
    } while(0)

static void check_close(double actual, double expected, double tol, const char* msg) {
    if(fabs(actual - expected) > tol) {
        printf("FAIL: %s (line %d): expected %.4f +- %.4f, got %.4f\n",
               msg, __LINE__, expected, tol, actual);
        failures++;
    }
}

static void test_ring_wrap(void) {
    ltw_telemetry_reset();
    for(int i = 0; i < 100; i++) ltw_telemetry_record_frame(10000);
    for(int i = 0; i < 1024; i++) ltw_telemetry_record_frame(20000);
    telemetry_summary_t s;
    ltw_telemetry_snapshot(&s);
    CHECK(s.frames == 1024, "ring wrap: frames capped at ring size");
    check_close(s.avg_fps, 50.0, 0.01, "ring wrap: avg_fps from last 1024 only");
    CHECK(s.median_us == 20000, "ring wrap: median from last 1024 only");
}

static void test_quantiles_and_stability(void) {
    ltw_telemetry_reset();
    for(int i = 0; i < 990; i++) ltw_telemetry_record_frame(16000);
    for(int i = 0; i < 9; i++) ltw_telemetry_record_frame(20000);
    ltw_telemetry_record_frame(100000);
    telemetry_summary_t s;
    ltw_telemetry_snapshot(&s);
    CHECK(s.frames == 1000, "quantiles: 1000 frames");
    check_close(s.avg_fps, 1000000.0 / 16120.0, 0.01, "quantiles: avg_fps 62.03");
    CHECK(s.median_us == 16000, "quantiles: median 16000");
    check_close(s.fps_p1, 62.5, 0.01, "quantiles: 1% low 62.5 fps");
    check_close(s.fps_p01, 50.0, 0.01, "quantiles: 0.1% low 50 fps");
    CHECK(s.max_us == 100000, "quantiles: max 100000");
    check_close(s.jitter_pct, 16.629, 0.05, "stability: jitter 16.63%");
    check_close(s.spike_pct, 0.1, 0.001, "stability: spike 0.1%");
    check_close(s.stability, 83.271, 0.1, "stability: score 83.27");
}

static void test_frame_clamped_to_one_second(void) {
    ltw_telemetry_reset();
    ltw_telemetry_record_frame(5000000);
    telemetry_summary_t s;
    ltw_telemetry_snapshot(&s);
    CHECK(s.max_us == 1000000, "clamp: frame time capped at 1s");
    CHECK(s.frames == 1, "clamp: frame counted");
}

static void test_event_ring_wrap(void) {
    ltw_telemetry_reset();
    for(int i = 0; i < 70; i++) {
        ltw_telemetry_add_event((uint8_t)(i % 200 + 1), (uint32_t)i);
    }
    CHECK(ltw_telemetry()->ev_count == LTW_TELEMETRY_MAX_EVENTS,
          "events: ring capped at max");
    uint32_t first = (ltw_telemetry()->ev_head + LTW_TELEMETRY_MAX_EVENTS -
                      ltw_telemetry()->ev_count) % LTW_TELEMETRY_MAX_EVENTS;
    uint32_t last = (ltw_telemetry()->ev_head + LTW_TELEMETRY_MAX_EVENTS - 1) %
                    LTW_TELEMETRY_MAX_EVENTS;
    CHECK(ltw_telemetry()->events[first].value == 6,
          "events: oldest 6 dropped (last 64 kept)");
    CHECK(ltw_telemetry()->events[last].value == 69, "events: newest kept");
}

static void test_self_overhead(void) {
    ltw_telemetry_reset();
    ltw_telemetry_record_frame(16000);
    ltw_telemetry_record_frame(16000);
    ltw_telemetry_add_self_overhead(500);
    ltw_telemetry_add_self_overhead(500);
    telemetry_summary_t s;
    ltw_telemetry_snapshot(&s);
    check_close(s.self_overhead_ns_per_frame, 500.0, 0.01,
                "self overhead: 1000ns over 2 frames");
}

static void test_bottleneck_labels(void) {
    telemetry_counters_t d;
    memset(&d, 0, sizeof(d));
    CHECK(strcmp(ltw_telemetry_bottleneck(&d, 500) , "unknown") == 0,
          "bottleneck: unknown without gpu time");
    d.gpu_us_total = 400000;
    CHECK(strcmp(ltw_telemetry_bottleneck(&d, 500), "gpu-bound") == 0,
          "bottleneck: gpu-bound at 80% of wall");
    d.gpu_us_total = 50000;
    CHECK(strcmp(ltw_telemetry_bottleneck(&d, 500), "cpu-bound") == 0,
          "bottleneck: cpu-bound at 10% of wall");
    memset(&d, 0, sizeof(d));
    d.gpu_us_total = 250000;
    d.shader_compiles = 3;
    d.shader_compile_us = 50000;
    CHECK(strcmp(ltw_telemetry_bottleneck(&d, 500), "shader-compile") == 0,
          "bottleneck: shader-compile wins");
    memset(&d, 0, sizeof(d));
    d.upload_bytes = 9000000;
    CHECK(strcmp(ltw_telemetry_bottleneck(&d, 500), "memory-bound") == 0,
          "bottleneck: memory-bound on 9MB uploads");
    d.upload_bytes = 0;
    d.gpu_us_total = 400000;
    CHECK(strcmp(ltw_telemetry_bottleneck(&d, 500), "gpu-bound") == 0,
          "bottleneck: gpu-bound when uploads cleared");
    d.shader_compiles = 3;
    d.shader_compile_us = 50000;
    CHECK(strcmp(ltw_telemetry_bottleneck(&d, 500), "shader-compile") == 0,
          "bottleneck: shader-compile outranks gpu");
}

static void test_json_contains_fields(void) {
    ltw_telemetry_reset();
    for(int i = 0; i < 10; i++) ltw_telemetry_record_frame(16000);
    ltw_telemetry_record_frame(80000);
    ltw_telemetry_add_event(LTW_EVENT_GL_ERROR, 1282);
    ltw_telemetry_add_self_overhead(250);
    telemetry_counters_t c;
    memset(&c, 0, sizeof(c));
    c.draw_calls = 1234;
    c.upload_bytes = 45678;
    telemetry_summary_t s;
    ltw_telemetry_snapshot(&s);
    char buf[LTW_TELEMETRY_JSON_SIZE];
    size_t len = ltw_telemetry_build_json(ltw_telemetry(), &c, &s, 500, "unknown", 42, buf, sizeof(buf));
    CHECK(len > 0, "json: built");
    CHECK(strstr(buf, "\"avg_fps\"") != NULL, "json: avg_fps key");
    CHECK(strstr(buf, "\"fps_p1\"") != NULL, "json: fps_p1 key");
    CHECK(strstr(buf, "\"fps_p01\"") != NULL, "json: fps_p01 key");
    CHECK(strstr(buf, "\"stability\"") != NULL, "json: stability key");
    CHECK(strstr(buf, "\"bottleneck\"") != NULL, "json: bottleneck key");
    CHECK(strstr(buf, "\"draw_calls\":1234") != NULL, "json: draw_calls value");
    CHECK(strstr(buf, "\"upload_bytes\":45678") != NULL, "json: upload_bytes value");
    CHECK(strstr(buf, "\"gl_errors\":0") != NULL, "json: gl_errors key");
    CHECK(strstr(buf, "\"events\"") != NULL, "json: events key");
    CHECK(strstr(buf, "1282") != NULL, "json: gl error event value");
    CHECK(strstr(buf, "\"recent_frames\"") != NULL, "json: recent_frames key");
    CHECK(strstr(buf, "\"self_overhead_ns_per_frame\"") != NULL,
          "json: self overhead key");
    CHECK(buf[len] == '\0', "json: NUL terminated at returned length");

    const char* fps_key = strstr(buf, "\"avg_fps\":");
    CHECK(fps_key != NULL, "json: parseable avg_fps");
    if(fps_key) {
        double parsed = strtod(fps_key + strlen("\"avg_fps\":"), NULL);
        check_close(parsed, s.avg_fps, 0.01, "json: avg_fps round-trip");
    }
}

static void test_json_two_frames_smoke(void) {
    ltw_telemetry_reset();
    ltw_telemetry_record_frame(1000);
    telemetry_summary_t s;
    ltw_telemetry_snapshot(&s);
    telemetry_counters_t c;
    memset(&c, 0, sizeof(c));
    char small[64];
    CHECK(ltw_telemetry_build_json(ltw_telemetry(), &c, &s, 500, "unknown", 42, small, sizeof(small)) == 0,
          "json: too-small buffer returns 0");
}

int main(void) {
    test_ring_wrap();
    test_quantiles_and_stability();
    test_frame_clamped_to_one_second();
    test_event_ring_wrap();
    test_self_overhead();
    test_bottleneck_labels();
    test_json_contains_fields();
    test_json_two_frames_smoke();
    if(failures) {
        printf("%d telemetry test(s) failed\n", failures);
        return 1;
    }
    printf("all telemetry core tests passed\n");
    return 0;
}
