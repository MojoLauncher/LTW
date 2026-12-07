#!/usr/bin/env python3
"""Tests for tools/analyze_telemetry.py (run: python3 tools/test_analyze_telemetry.py)."""
import io
import json
import os
import sys
import tempfile
import contextlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import analyze_telemetry as at

FAILURES = 0


def check(cond, msg):
    global FAILURES
    if not cond:
        print(f"FAIL: {msg}")
        FAILURES += 1


def snap(ts, interval_ms, avg, p1, p01, stab, bottleneck, counters):
    return {
        "version": 1,
        "timestamp_us": ts,
        "interval_ms": interval_ms,
        "frames": 30,
        "avg_fps": avg,
        "fps_p1": p1,
        "fps_p01": p01,
        "jitter_pct": 10.0,
        "spike_pct": 1.0,
        "stability": stab,
        "median_us": 16000,
        "max_us": 100000,
        "bottleneck": bottleneck,
        "counters": counters,
        "self_overhead_ns_per_frame": 250.0,
        "events": [],
        "recent_frames": [16000] * 30,
    }


def write_fixture(path, snapshots):
    with open(path, "w") as f:
        json.dump(snapshots[0], f)


def test_summarize_single():
    s = snap(1000, 500, 59.9, 55.0, 50.0, 88.0, "gpu-bound",
             {"draw_calls": 1000, "shader_compiles": 1, "shader_compile_us": 1000,
              "upload_bytes": 1000, "gl_errors": 0})
    row = at.summarize(s)
    check(row["avg_fps"] == 59.9, "summarize avg_fps")
    check(row["fps_p1"] == 55.0, "summarize 1% low")
    check(row["fps_p01"] == 50.0, "summarize 0.1% low")
    check(row["stability"] == 88.0, "summarize stability")
    check(row["bottleneck"] == "gpu-bound", "summarize bottleneck")


def test_rates_from_two_snapshots():
    counters = lambda d, c, u, g: {"draw_calls": d, "shader_compiles": 2,
                                   "shader_compile_us": c, "upload_bytes": u,
                                   "gl_errors": g}
    a = snap(0, 500, 60.0, 55.0, 50.0, 90.0, "unknown", counters(0, 0, 0, 0))
    b = snap(500_000, 500, 60.0, 55.0, 50.0, 90.0, "unknown", counters(6000, 900000, 4_000_000, 3))
    rows = at.compute_rates([a, b])
    check(abs(rows["draws_per_s"] - 12000.0) < 0.01, f"rates draws/s, got {rows['draws_per_s']}")
    check(abs(rows["shader_compile_ms_per_s"] - 1800.0) < 0.01,
          f"rates compile ms/s, got {rows['shader_compile_ms_per_s']}")
    check(abs(rows["upload_mb_per_s"] - 7.629) < 0.01,
          f"rates upload MiB/s, got {rows['upload_mb_per_s']}")
    check(rows["gl_errors_per_s"] == 6.0, "rates gl_errors/s")


def test_ranking_compile_first():
    counters = lambda d, c: {"draw_calls": d, "shader_compiles": 2,
                             "shader_compile_us": c, "upload_bytes": 0, "gl_errors": 0}
    a = snap(0, 500, 60.0, 55.0, 50.0, 90.0, "unknown", counters(0, 0))
    b = snap(500_000, 500, 60.0, 55.0, 50.0, 90.0, "unknown", counters(1000, 900000))
    ranking = at.rank_bottlenecks([a, b])
    check(ranking[0][0] == "B3", f"ranking first is B3, got {ranking[0][0]}")
    check(ranking[0][1] > 0, "ranking B3 score positive")
    ids = [r[0] for r in ranking]
    check(ids == ["B3", "B1", "B2", "B4", "B5"], f"ranking order, got {ids}")


def test_main_output():
    counters = {"draw_calls": 3000, "shader_compiles": 1, "shader_compile_us": 500,
                "upload_bytes": 1000, "gl_errors": 0}
    with tempfile.TemporaryDirectory() as d:
        p = os.path.join(d, "telemetry.json")
        write_fixture(p, [snap(0, 500, 59.9, 55.0, 50.0, 88.0, "gpu-bound", counters)])
        buf = io.StringIO()
        with contextlib.redirect_stdout(buf):
            rc = at.main(["analyze_telemetry.py", p])
    out = buf.getvalue()
    check(rc == 0, "main exit code 0")
    check("59.90" in out or "59.9" in out, "main prints avg fps")
    check("55.0" in out, "main prints 1% low")
    check("50.0" in out, "main prints 0.1% low")
    check("88" in out, "main prints stability")
    check("gpu-bound" in out, "main prints bottleneck")
    check("B1" in out and "B5" in out, "main prints B1-B5 ranking")


if __name__ == "__main__":
    test_summarize_single()
    test_rates_from_two_snapshots()
    test_ranking_compile_first()
    test_main_output()
    if FAILURES:
        print(f"{FAILURES} analyzer test(s) failed")
        sys.exit(1)
    print("all analyzer tests passed")
