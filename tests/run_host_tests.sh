#!/bin/sh
set -e
cd "$(dirname "$0")/.."
cc=${CC:-gcc}
TW=ltw/src/main/tinywrapper

$cc -Wall -Wextra -o /tmp/ltw_test_string_concat tests/test_string_concat.c \
    $TW/string_utils.c
/tmp/ltw_test_string_concat

$cc -Wall -Wextra -o /tmp/ltw_test_telemetry_core tests/test_telemetry_core.c \
    $TW/telemetry.c -I$TW -lm
/tmp/ltw_test_telemetry_core

$cc -Wall -Wextra -o /tmp/ltw_test_telemetry_writer tests/test_telemetry_writer.c \
    $TW/telemetry.c $TW/telemetry_writer.c -Itests/stub -I$TW -lm -pthread
/tmp/ltw_test_telemetry_writer
