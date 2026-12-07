#!/bin/sh
set -e
cd "$(dirname "$0")/.."
cc=${CC:-gcc}
$cc -Wall -Wextra -o /tmp/ltw_test_string_concat tests/test_string_concat.c \
    ltw/src/main/tinywrapper/string_utils.c
/tmp/ltw_test_string_concat
