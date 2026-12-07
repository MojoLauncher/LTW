/**
 * Created by: artDev
 * Copyright (c) 2025 artDev, SerpentSpirale, CADIndie.
 * For use under LGPL-3.0
 */

#ifndef LTW_LOG_H
#define LTW_LOG_H

#include <stdbool.h>
#include <stddef.h>
#include "libraryinternal.h"

INTERNAL void ltw_log_printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
INTERNAL bool ltw_probe_writable(const char *dir, char *errbuf, size_t errbuf_size);

#endif //LTW_LOG_H
