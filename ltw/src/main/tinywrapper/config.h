/**
 * Created by: artDev
 * Copyright (c) 2025 artDev, SerpentSpirale, CADIndie.
 * For use under LGPL-3.0
 */

#ifndef LTW_CONFIG_H
#define LTW_CONFIG_H

#include <stdbool.h>
#include "libraryinternal.h"

INTERNAL const char* ltw_base_dir(void);
INTERNAL void ltw_conf_load(void);
INTERNAL bool ltw_conf_telemetry(void);
INTERNAL const char* ltw_conf_source(void);

#endif //LTW_CONFIG_H
