#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#include "telemetry.h"
#include "telemetry_writer.h"

void ltw_stats_fill_counters(telemetry_counters_t *out) {
    memset(out, 0, sizeof(*out));
}

static int failures = 0;

#define CHECK(cond, msg)                                                       \
    do {                                                                       \
        if(!(cond)) {                                                          \
            printf("FAIL: %s (line %d)\n", msg, __LINE__);                     \
            failures++;                                                        \
        }                                                                      \
    } while(0)

static void test_tick_writes_json_and_removes_temp(void) {
    const char* dir = "/tmp/ltw_telemetry_test";
    mkdir(dir, 0755);
    char path[256], tmp[300];
    snprintf(path, sizeof(path), "%s/telemetry.json", dir);
    snprintf(tmp, sizeof(tmp), "%s.tmp", path);
    unlink(path);
    unlink(tmp);
    setenv("LTW_TELEMETRY_FILE", path, 1);

    for(int i = 0; i < 30; i++) ltw_telemetry_record_frame(16000);
    ltw_telemetry_record_frame(90000);
    ltw_telemetry_add_self_overhead(300);
    telemetry_counters_t counters;
    memset(&counters, 0, sizeof(counters));
    counters.draw_calls = 4242;

    ltw_telemetry_writer_tick(&counters, 500);

    struct stat st;
    CHECK(stat(path, &st) == 0, "tick: json file written");
    CHECK(stat(tmp, &st) != 0, "tick: temp file renamed away");

    FILE* f = fopen(path, "rb");
    CHECK(f != NULL, "tick: json readable");
    if(f) {
        char buf[LTW_TELEMETRY_JSON_SIZE];
        size_t len = fread(buf, 1, sizeof(buf) - 1, f);
        buf[len] = '\0';
        fclose(f);
        CHECK(strstr(buf, "\"draw_calls\":4242") != NULL, "tick: counters present");
        CHECK(strstr(buf, "\"avg_fps\"") != NULL, "tick: summary present");
        CHECK(strstr(buf, "\"interval_ms\":500") != NULL, "tick: interval present");
        const char* fps_key = strstr(buf, "\"avg_fps\":");
        CHECK(fps_key != NULL, "tick: parseable avg_fps");
        if(fps_key) {
            double fps = strtod(fps_key + strlen("\"avg_fps\":"), NULL);
            CHECK(fps > 54.0 && fps < 55.0, "tick: avg_fps plausible");
        }
    }
    unlink(path);
}

static void test_base_dir_structure_and_session_file(void) {
    const char* base = "/tmp/ltw_base_test";
    char dir[256];
    snprintf(dir, sizeof(dir), "%s/telemetry", base);
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "rm -rf %s", base);
    if(system(cmd) != 0) {
        /* ignore */
    }
    setenv("LTW_BASE_DIR", base, 1);
    unsetenv("LTW_TELEMETRY_FILE");
    unsetenv("LTW_TELEMETRY_FALLBACK_DIR");

    ltw_telemetry_reset();
    ltw_telemetry_record_frame(16000);
    telemetry_counters_t counters;
    memset(&counters, 0, sizeof(counters));
    ltw_telemetry_writer_tick(&counters, 500);

    struct stat st;
    CHECK(stat(dir, &st) == 0 && S_ISDIR(st.st_mode), "base dir: telemetry dir created");
    snprintf(dir, sizeof(dir), "%s/logs", base);
    CHECK(stat(dir, &st) == 0 && S_ISDIR(st.st_mode), "base dir: logs dir created");

    snprintf(dir, sizeof(dir), "%s/telemetry", base);
    DIR* d = opendir(dir);
    CHECK(d != NULL, "base dir: telemetry dir listable");
    int session_files = 0;
    if(d) {
        struct dirent* e;
        while((e = readdir(d)) != NULL) {
            if(strncmp(e->d_name, "telemetry-", 10) == 0 &&
               strstr(e->d_name, ".json") != NULL) {
                session_files++;
            }
        }
        closedir(d);
    }
    CHECK(session_files == 1, "base dir: exactly one telemetry-*.json session file");
    snprintf(cmd, sizeof(cmd), "rm -rf %s", base);
    if(system(cmd) != 0) {
        /* ignore */
    }
}

static void test_fallback_when_primary_unwritable(void) {
    const char* fbdir = "/tmp/ltw_telemetry_fb";
    mkdir(fbdir, 0755);
    char fbpath[256];
    snprintf(fbpath, sizeof(fbpath), "%s/telemetry.json", fbdir);
    unlink(fbpath);
    setenv("LTW_TELEMETRY_FALLBACK_DIR", fbdir, 1);
    setenv("LTW_TELEMETRY_FILE", "/nonexistent_dir_xyz_987/telemetry.json", 1);

    ltw_telemetry_reset();
    ltw_telemetry_record_frame(16000);
    telemetry_counters_t counters;
    memset(&counters, 0, sizeof(counters));
    counters.draw_calls = 77;
    ltw_telemetry_writer_tick(&counters, 500);

    struct stat st;
    CHECK(stat(fbpath, &st) == 0, "fallback: json written to fallback dir");
    FILE* f = fopen(fbpath, "rb");
    CHECK(f != NULL, "fallback: readable");
    if(f) {
        char buf[2048];
        size_t len = fread(buf, 1, sizeof(buf) - 1, f);
        buf[len] = '\0';
        fclose(f);
        CHECK(strstr(buf, "\"draw_calls\":77") != NULL, "fallback: content valid");
    }
    unlink(fbpath);
}

static void test_documents_fallback_when_no_fallback_dir_env(void) {
    const char* docsdir = "/tmp/ltw_docs_fallback";
    char docspath[256];
    snprintf(docspath, sizeof(docspath), "%s/telemetry.json", docsdir);
    unlink(docspath);
    setenv("LTW_DOCS_DIR", docsdir, 1);
    unsetenv("LTW_TELEMETRY_FALLBACK_DIR");
    setenv("LTW_TELEMETRY_FILE", "/nonexistent_dir_xyz_987/telemetry.json", 1);

    ltw_telemetry_reset();
    ltw_telemetry_record_frame(16000);
    telemetry_counters_t counters;
    memset(&counters, 0, sizeof(counters));
    ltw_telemetry_writer_tick(&counters, 500);

    struct stat st;
    CHECK(stat(docspath, &st) == 0, "docs fallback: json written to Documents-like dir");
    CHECK(stat(docsdir, &st) == 0 && S_ISDIR(st.st_mode),
          "docs fallback: dir auto-created");
    unlink(docspath);
}

static void test_tick_no_path_is_noop(void) {
    setenv("LTW_TELEMETRY_FILE", "", 1);
    telemetry_counters_t counters;
    memset(&counters, 0, sizeof(counters));
    ltw_telemetry_record_frame(16000);
    ltw_telemetry_writer_tick(&counters, 500);
    CHECK(1, "noop: no crash with empty path");
}

int main(void) {
    test_tick_writes_json_and_removes_temp();
    test_base_dir_structure_and_session_file();
    test_fallback_when_primary_unwritable();
    test_documents_fallback_when_no_fallback_dir_env();
    test_tick_no_path_is_noop();
    if(failures) {
        printf("%d telemetry writer test(s) failed\n", failures);
        return 1;
    }
    printf("all telemetry writer tests passed\n");
    return 0;
}
