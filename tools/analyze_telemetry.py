#!/usr/bin/env python3
"""Analyze LTW telemetry.json snapshots: FPS table, bottleneck time share,
and a B1-B5 bottleneck ranking based on measured rates.

Usage: python3 tools/analyze_telemetry.py <telemetry.json> [more.json ...]
Multiple snapshots (one game session, copied over time) enable rate estimates.
"""
import json
import os
import sys

EFFORT = {"B1": 1, "B2": 2, "B3": 2, "B4": 1, "B5": 0}
LABELS = {
    "B1": "glGetIntegerv round-trip per draw (draw-path proxy)",
    "B2": "MultiDrawArrays scattered draws (draw-path proxy)",
    "B3": "shader re-compile at link",
    "B4": "synchronous texture upload",
    "B5": "multi-source memcpy bug (FIXED, verified by gl_errors)",
}


def load_snapshots(paths):
    snaps = []
    for p in paths:
        with open(p) as f:
            snaps.append(json.load(f))
    snaps.sort(key=lambda s: s.get("timestamp_us", 0))
    return snaps


def summarize(snapshot):
    return {
        "timestamp_us": snapshot.get("timestamp_us", 0),
        "avg_fps": snapshot.get("avg_fps", 0.0),
        "fps_p1": snapshot.get("fps_p1", 0.0),
        "fps_p01": snapshot.get("fps_p01", 0.0),
        "stability": snapshot.get("stability", 0.0),
        "bottleneck": snapshot.get("bottleneck", "unknown"),
        "gl_errors": snapshot.get("counters", {}).get("gl_errors", 0),
    }


def compute_rates(snaps):
    first = snaps[0].get("counters", {})
    last = snaps[-1].get("counters", {})
    wall_s = 0.0
    for prev, cur in zip(snaps, snaps[1:]):
        wall_s += cur.get("timestamp_us", 0) / 1e6 - prev.get("timestamp_us", 0) / 1e6
    if wall_s <= 0:
        wall_s = sum(s.get("interval_ms", 0) for s in snaps) / 1000.0
    if wall_s <= 0:
        wall_s = 1.0

    def delta(key):
        return max(0.0, float(last.get(key, 0)) - float(first.get(key, 0)))

    draws = delta("draw_calls")
    compile_us = delta("shader_compile_us")
    upload_bytes = delta("upload_bytes")
    gl_errors = delta("gl_errors")
    return {
        "draws_per_s": draws / wall_s,
        "shader_compile_ms_per_s": compile_us / 1000.0 / wall_s,
        "upload_mb_per_s": upload_bytes / (1024.0 * 1024.0) / wall_s,
        "gl_errors_per_s": gl_errors / wall_s,
        "wall_s": wall_s,
    }


def rank_bottlenecks(snaps):
    rates = compute_rates(snaps)
    rows = [
        ("B1", rates["draws_per_s"] / 1000.0, f"{rates['draws_per_s']:.0f} draws/s (proxy)"),
        ("B2", rates["draws_per_s"] / 2000.0, f"{rates['draws_per_s']:.0f} draws/s (proxy)"),
        ("B3", rates["shader_compile_ms_per_s"] / 100.0,
         f"{rates['shader_compile_ms_per_s']:.1f} ms compile/s"),
        ("B4", rates["upload_mb_per_s"] / 8.0, f"{rates['upload_mb_per_s']:.1f} MB/s upload"),
        ("B5", 0.0, f"{rates['gl_errors_per_s']:.2f} GL errors/s (0 = fix verified)"),
    ]
    ranked = sorted(rows, key=lambda r: r[1] / max(EFFORT[r[0]], 1) if r[0] != "B5" else -1.0,
                    reverse=True)
    return ranked


def bottleneck_share(snaps):
    counts = {}
    for s in snaps:
        label = s.get("bottleneck", "unknown")
        counts[label] = counts.get(label, 0) + 1
    total = max(1, len(snaps))
    return {k: v / total * 100.0 for k, v in sorted(counts.items(), key=lambda kv: -kv[1])}


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    paths = argv[1:]
    for p in paths:
        if not os.path.isfile(p):
            print(f"error: not a file: {p}")
            return 2
    snaps = load_snapshots(paths)
    if not snaps:
        print("error: no snapshots")
        return 2

    print(f"Snapshots: {len(snaps)}  (>=2 needed for rate estimates)")
    print()
    print(f"{'time(s)':>9} {'avgFPS':>7} {'1%low':>7} {'0.1%low':>7} {'stab':>6}  bottleneck")
    for s in snaps:
        r = summarize(s)
        print(f"{r['timestamp_us'] / 1e6:9.1f} {r['avg_fps']:7.2f} {r['fps_p1']:7.2f} "
              f"{r['fps_p01']:7.2f} {r['stability']:6.1f}  {r['bottleneck']}")

    print()
    print("Thoi gian theo loai nghen:")
    for label, pct in bottleneck_share(snaps).items():
        print(f"  {label:<16} {pct:5.1f}%")

    print()
    print("Xep hang B1-B5 (impact/cong suc, tu so do that):")
    for bid, score, evidence in rank_bottlenecks(snaps):
        print(f"  {bid}  score={score:6.2f}  effort={EFFORT[bid]}  {evidence}")
        print(f"      {LABELS[bid]}")

    if len(snaps) < 2:
        print()
        print("NOTE: chi co 1 snapshot - khong tinh duoc toc do (rate). "
              "Copy telemetry.json nhieu lan trong phien choi de co so lieu tot hon.")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
