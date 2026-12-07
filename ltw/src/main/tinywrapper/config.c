/**
 * Created by: artDev
 * Copyright (c) 2025 artDev, SerpentSpirale, CADIndie.
 * For use under LGPL-3.0
 */

#include "config.h"
#include "env.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

#define LTW_BASE_DIR_DEFAULT "/storage/emulated/0/LTW"
#define LTW_CONF_DEFAULT "# LTW config\n# Dat telemetry=0 de tat thu nghiem telemetry.\ntelemetry=1\n"

static bool conf_telemetry;
static const char *conf_source = "default";

const char* ltw_base_dir(void) {
    const char *base = getenv("LTW_BASE_DIR");
    if(base != NULL && *base != 0) return base;
    return LTW_BASE_DIR_DEFAULT;
}

static bool parse_bool(const char *value) {
    return strcmp(value, "1") == 0 || strcmp(value, "true") == 0 ||
           strcmp(value, "on") == 0 || strcmp(value, "yes") == 0;
}

static void conf_trim(char *s) {
    size_t len = strlen(s);
    while(len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r' ||
                      s[len - 1] == ' ' || s[len - 1] == '\t')) {
        s[--len] = '\0';
    }
}

static void conf_write_default(const char *path, bool telemetry) {
    FILE *f = fopen(path, "w");
    if(f == NULL) return;
    fputs(LTW_CONF_DEFAULT, f);
    if(!telemetry) {
        fputs("telemetry=0\n", f);
    }
    fclose(f);
}

void ltw_conf_load(void) {
    char path[512];
    snprintf(path, sizeof(path), "%s/ltw.conf", ltw_base_dir());
    FILE *f = fopen(path, "r");
    if(f == NULL) {
        const char *env = getenv("LTW_TELEMETRY");
        bool env_set = env != NULL && *env != 0;
        conf_telemetry = env_set ? env_istrue("LTW_TELEMETRY") : true;
        conf_source = "default";
        mkdir(ltw_base_dir(), 0755);
        conf_write_default(path, conf_telemetry);
        return;
    }
    conf_telemetry = false;
    conf_source = "file";
    char line[256];
    bool telemetry_seen = false;
    while(fgets(line, sizeof(line), f) != NULL) {
        conf_trim(line);
        if(line[0] == '#' || line[0] == '\0') continue;
        char *eq = strchr(line, '=');
        if(eq == NULL) continue;
        *eq = '\0';
        char *key = line;
        char *value = eq + 1;
        conf_trim(key);
        conf_trim(value);
        if(strcmp(key, "telemetry") == 0) {
            conf_telemetry = parse_bool(value);
            telemetry_seen = true;
        }
    }
    fclose(f);
    if(!telemetry_seen) {
        conf_telemetry = env_istrue("LTW_TELEMETRY");
        conf_source = "file+env";
    }
}

bool ltw_conf_telemetry(void) {
    return conf_telemetry;
}

const char* ltw_conf_source(void) {
    return conf_source;
}
