#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#include "ltwlog.h"

static int failures = 0;

#define CHECK(cond, msg)                                                       \
    do {                                                                       \
        if(!(cond)) {                                                          \
            printf("FAIL: %s (line %d)\n", msg, __LINE__);                     \
            failures++;                                                        \
        }                                                                      \
    } while(0)

static void remove_base(const char *base) {
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "rm -rf %s", base);
    if(system(cmd) != 0) {
        /* ignore */
    }
}

static int count_log_files(const char *base) {
    char dir[512];
    snprintf(dir, sizeof(dir), "%s/logs", base);
    DIR *d = opendir(dir);
    if(!d) return -1;
    int count = 0;
    struct dirent *e;
    while((e = readdir(d)) != NULL) {
        if(strncmp(e->d_name, "ltw.log", 7) == 0) count++;
    }
    closedir(d);
    return count;
}

static long file_size(const char *path) {
    struct stat st;
    if(stat(path, &st) != 0) return -1;
    return (long) st.st_size;
}

static void test_rotation_on_size(void) {
    const char *base = "/tmp/ltwlog_test1";
    remove_base(base);
    setenv("LTW_BASE_DIR", base, 1);
    char dir[512];
    snprintf(dir, sizeof(dir), "%s/logs", base);
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "mkdir -p %s", dir);
    if(system(cmd) != 0) {
        /* ignore */
    }
    char big[512];
    snprintf(big, sizeof(big), "%s/logs/ltw.log", base);
    FILE *f = fopen(big, "w");
    CHECK(f != NULL, "log: seed file created");
    if(f) {
        char chunk[1025];
        memset(chunk, 'x', sizeof(chunk) - 1);
        chunk[1024] = '\0';
        for(int i = 0; i < 1100; i++) fputs(chunk, f);
        fclose(f);
    }
    CHECK(file_size(big) > 1024 * 1024, "log: seed exceeds 1MB");
    ltw_log_printf("startup line\n");
    char rotated[512];
    snprintf(rotated, sizeof(rotated), "%s/logs/ltw.log.1", base);
    CHECK(file_size(rotated) > 1024 * 1024, "log: oversized log rotated to .1");
    CHECK(file_size(big) < 1024 * 1024, "log: fresh ltw.log is small");
    remove_base(base);
}

static void test_file_count_capped(void) {
    const char *base = "/tmp/ltwlog_test2";
    remove_base(base);
    setenv("LTW_BASE_DIR", base, 1);
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "mkdir -p %s/logs", base);
    if(system(cmd) != 0) {
        /* ignore */
    }
    for(int i = 1; i <= 5; i++) {
        char path[512];
        snprintf(path, sizeof(path), "%s/logs/ltw.log.%d", base, i);
        FILE *f = fopen(path, "w");
        if(f) {
            fputs("old\n", f);
            fclose(f);
        }
    }
    ltw_log_printf("startup\n");
    int count = count_log_files(base);
    CHECK(count > 0, "log: files exist after write");
    CHECK(count <= 3, "log: at most 3 ltw.log* files kept");
    remove_base(base);
}

static void test_probe_writable(void) {
    char err[256];
    CHECK(ltw_probe_writable("/tmp", err, sizeof(err)), "probe: /tmp writable");
    CHECK(err[0] == '\0', "probe: no error on success");
    CHECK(!ltw_probe_writable("/proc/nonexistent_dir_xyz", err, sizeof(err)),
          "probe: bad dir not writable");
    CHECK(err[0] != '\0', "probe: reason reported");
}

int main(void) {
    test_rotation_on_size();
    test_file_count_capped();
    test_probe_writable();
    if(failures) {
        printf("%d ltwlog test(s) failed\n", failures);
        return 1;
    }
    printf("all ltwlog tests passed\n");
    return 0;
}
