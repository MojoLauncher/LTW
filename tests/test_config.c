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

int main(void) {
    test_file_wins_over_env();
    test_file_enables();
    test_default_created_when_missing();
    test_default_honors_env();
    if(failures) {
        printf("%d config test(s) failed\n", failures);
        return 1;
    }
    printf("all config tests passed\n");
    return 0;
}
