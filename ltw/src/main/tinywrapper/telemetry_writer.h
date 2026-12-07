/**
 * Created by: artDev
 * Copyright (c) 2025 artDev, SerpentSpirale, CADIndie.
 * For use under LGPL-3.0
 */

#ifndef LTW_TELEMETRY_WRITER_H
#define LTW_TELEMETRY_WRITER_H

#include <stdbool.h>
#include <stdint.h>
#include "telemetry.h"

INTERNAL bool ltw_telemetry_active(void);
INTERNAL bool ltw_telemetry_writer_start(void);
INTERNAL void ltw_telemetry_writer_stop(void);
INTERNAL void ltw_telemetry_writer_tick(const telemetry_counters_t *current, uint64_t interval_ms);

#endif //LTW_TELEMETRY_WRITER_H
