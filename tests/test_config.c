#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "config.h"

static int failures = 0;

#define CHECK(cond, msg)                                                       \
    do {                                                                       \
        if(!(cond)) {                                                          \
            printf("FAIL: %s (line %d)\n", msg, __LINE__);                     \
            failures++;                                                        \
        }                                                                      \
    } while(0)

static void write_conf(const char *base, const char *content) {
    char path[512];
    snprintf(path, sizeof(path), "%s/ltw.conf", base);
    FILE *f = fopen(path, "w");
    if(f) {
        fputs(content, f);
        fclose(f);
    }
}

static void remove_base(const char *base) {
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "rm -rf %s", base);
    if(system(cmd) != 0) {
        /* ignore */
    }
}

static void test_file_wins_over_env(void) {
    const char *base = "/tmp/ltw_conf_test1";
    remove_base(base);
    mkdir(base, 0755);
    write_conf(base, "# comment\ntelemetry=0\n");
    setenv("LTW_TELEMETRY", "1", 1);
    setenv("LTW_BASE_DIR", base, 1);
    ltw_conf_load();
    CHECK(!ltw_conf_telemetry(), "conf: file telemetry=0 wins over env=1");
    CHECK(strcmp(ltw_conf_source(), "file") == 0, "conf: source is file");
    remove_base(base);
}

static void test_file_enables(void) {
    const char *base = "/tmp/ltw_conf_test2";
    remove_base(base);
    mkdir(base, 0755);
    write_conf(base, "telemetry=1\n");
    unsetenv("LTW_TELEMETRY");
    setenv("LTW_BASE_DIR", base, 1);
    ltw_conf_load();
    CHECK(ltw_conf_telemetry(), "conf: file telemetry=1 enables");
    remove_base(base);
}

static void test_default_created_when_missing(void) {
    const char *base = "/tmp/ltw_conf_test3";
    remove_base(base);
    unsetenv("LTW_TELEMETRY");
    setenv("LTW_BASE_DIR", base, 1);
    ltw_conf_load();
    CHECK(ltw_conf_telemetry(), "conf: missing file defaults to telemetry=1");
    CHECK(strcmp(ltw_conf_source(), "default") == 0, "conf: source is default");
    struct stat st;
    char path[512];
    snprintf(path, sizeof(path), "%s/ltw.conf", base);
    CHECK(stat(path, &st) == 0, "conf: default ltw.conf created");
    remove_base(base);
}

static void test_default_honors_env(void) {
    const char *base = "/tmp/ltw_conf_test4";
    remove_base(base);
    setenv("LTW_TELEMETRY", "0", 1);
    setenv("LTW_BASE_DIR", base, 1);
    ltw_conf_load();
    CHECK(!ltw_conf_telemetry(), "conf: default honors env=0 on first boot");
    char path[512];
    snprintf(path, sizeof(path), "%s/ltw.conf", base);
    FILE *f = fopen(path, "r");
    CHECK(f != NULL, "conf: file created reflecting env");
    if(f) {
        char buf[256];
        size_t n = fread(buf, 1, sizeof(buf) - 1, f);
        buf[n] = '\0';
        fclose(f);
        CHECK(strstr(buf, "telemetry=0") != NULL, "conf: created file contains telemetry=0");
    }
    remove_base(base);
}

static void read_conf(const char *base, char *buf, size_t size) {
    char path[512];
    snprintf(path, sizeof(path), "%s/ltw.conf", base);
    buf[0] = '\0';
    FILE *f = fopen(path, "rb");
    if(!f) return;
    size_t n = fread(buf, 1, size - 1, f);
    buf[n] = '\0';
    fclose(f);
}

static void test_existing_file_never_overwritten(void) {
    const char *base = "/tmp/ltw_conf_test5";
    remove_base(base);
    mkdir(base, 0755);
    const char *custom = "telemetry=0\nmy_custom_key=hello world\n";
    write_conf(base, custom);
    setenv("LTW_TELEMETRY", "1", 1);
    setenv("LTW_BASE_DIR", base, 1);
    ltw_conf_load();
    CHECK(!ltw_conf_telemetry(), "conf: existing telemetry=0 respected");
    char buf[512];
    read_conf(base, buf, sizeof(buf));
    CHECK(strcmp(buf, custom) == 0, "conf: existing file content byte-identical after load");
    remove_base(base);
}

static void test_empty_file_preserved(void) {
    const char *base = "/tmp/ltw_conf_test6";
    remove_base(base);
    mkdir(base, 0755);
    write_conf(base, "");
    setenv("LTW_BASE_DIR", base, 1);
    ltw_conf_load();
    char path[512];
    snprintf(path, sizeof(path), "%s/ltw.conf", base);
    struct stat st;
    CHECK(stat(path, &st) == 0 && st.st_size == 0, "conf: empty file left empty, not overwritten");
    remove_base(base);
}

static void test_readonly_file_preserved(void) {
    const char *base = "/tmp/ltw_conf_test7";
    remove_base(base);
    mkdir(base, 0755);
    const char *content = "telemetry=1\n# user edited\n";
    write_conf(base, content);
    char path[512];
    snprintf(path, sizeof(path), "%s/ltw.conf", base);
    chmod(path, 0444);
    setenv("LTW_BASE_DIR", base, 1);
    ltw_conf_load();
    char buf[512];
    read_conf(base, buf, sizeof(buf));
    CHECK(strcmp(buf, content) == 0, "conf: read-only file content unchanged");
    CHECK(ltw_conf_telemetry(), "conf: read-only file still parsed");
    chmod(path, 0644);
    remove_base(base);
}

static void test_parser_robust_to_weird_lines(void) {
    const char *base = "/tmp/ltw_conf_test8";
    remove_base(base);
    mkdir(base, 0755);
    char weird[1024];
    int off = 0;
    off += snprintf(weird + off, sizeof(weird) - off, "this line has no equals\n");
    off += snprintf(weird + off, sizeof(weird) - off, "=valueonly\n");
    off += snprintf(weird + off, sizeof(weird) - off, "   \t \n");
    off += snprintf(weird + off, sizeof(weird) - off, "#comment only\n");
    off += snprintf(weird + off, sizeof(weird) - off, "telemetry = yes\n");
    off += snprintf(weird + off, sizeof(weird) - off, "telemetry=off\n");
    for(int i = 0; i < 3 && off < 900; i++) {
        off += snprintf(weird + off, sizeof(weird) - off,
                        "very_long_garbage_line_%040d_without_equals\n", i);
    }
    off += snprintf(weird + off, sizeof(weird) - off, "telemetry=1\n");
    write_conf(base, weird);
    setenv("LTW_BASE_DIR", base, 1);
    ltw_conf_load();
    CHECK(ltw_conf_telemetry(), "conf: parser survives weird lines, last key wins");
    CHECK(strcmp(ltw_conf_source(), "file") == 0, "conf: weird-line file still source=file");
    remove_base(base);
}

int main(void) {
    test_file_wins_over_env();
    test_file_enables();
    test_default_created_when_missing();
    test_default_honors_env();
    test_existing_file_never_overwritten();
    test_empty_file_preserved();
    test_readonly_file_preserved();
    test_parser_robust_to_weird_lines();
    if(failures) {
        printf("%d config test(s) failed\n", failures);
        return 1;
    }
    printf("all config tests passed\n");
    return 0;
}
