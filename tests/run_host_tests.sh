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
    $TW/telemetry.c $TW/telemetry_writer.c $TW/config.c $TW/ltwlog.c $TW/env.c \
    -Itests/stub -I$TW -lm -pthread
/tmp/ltw_test_telemetry_writer

$cc -Wall -Wextra -o /tmp/ltw_test_config tests/test_config.c \
    $TW/config.c $TW/env.c -I$TW
/tmp/ltw_test_config

$cc -Wall -Wextra -o /tmp/ltw_test_ltwlog tests/test_ltwlog.c \
    $TW/ltwlog.c $TW/config.c $TW/env.c -I$TW
/tmp/ltw_test_ltwlog

if command -v javac >/dev/null 2>&1; then
  mkdir -p /tmp/ltw_java_tests
  javac -d /tmp/ltw_java_tests \
    renderer-plugin/src/main/java/git/artdeell/ltw/rendererplugin/telemetry/TelemetryData.java \
    renderer-plugin/src/main/java/git/artdeell/ltw/rendererplugin/telemetry/TelemetryParser.java \
    renderer-plugin/src/main/java/git/artdeell/ltw/rendererplugin/telemetry/TelemetryReader.java \
    renderer-plugin/src/main/java/git/artdeell/ltw/rendererplugin/telemetry/StorageSetup.java \
    renderer-plugin/src/main/java/git/artdeell/ltw/rendererplugin/telemetry/LtwConfig.java \
    renderer-plugin/src/main/java/git/artdeell/ltw/rendererplugin/telemetry/DemoData.java \
    renderer-plugin/src/test/java/git/artdeell/ltw/rendererplugin/telemetry/TelemetryJavaTests.java \
    renderer-plugin/src/test/java/git/artdeell/ltw/rendererplugin/telemetry/StorageSetupJavaTests.java \
    renderer-plugin/src/test/java/git/artdeell/ltw/rendererplugin/telemetry/ReaderNewestJavaTests.java \
    renderer-plugin/src/test/java/git/artdeell/ltw/rendererplugin/telemetry/LtwConfigJavaTests.java \
    renderer-plugin/src/test/java/git/artdeell/ltw/rendererplugin/telemetry/DemoDataJavaTests.java
  java -cp /tmp/ltw_java_tests git.artdeell.ltw.rendererplugin.telemetry.TelemetryJavaTests
  java -cp /tmp/ltw_java_tests git.artdeell.ltw.rendererplugin.telemetry.StorageSetupJavaTests
  java -cp /tmp/ltw_java_tests git.artdeell.ltw.rendererplugin.telemetry.ReaderNewestJavaTests
  java -cp /tmp/ltw_java_tests git.artdeell.ltw.rendererplugin.telemetry.LtwConfigJavaTests
  java -cp /tmp/ltw_java_tests git.artdeell.ltw.rendererplugin.telemetry.DemoDataJavaTests
else
  echo "javac not found - skipping java telemetry tests"
fi
