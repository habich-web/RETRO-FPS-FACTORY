"""Compare identical fixed-seed sector-renderer runs with wall arrays off/on."""
import argparse
import csv
import json
import math
from pathlib import Path

REQUIRED = {
    "elapsed_s", "frames", "average_fps",
    "average_render_submit_ms", "average_swap_wait_ms",
}


def read_csv(path):
    with Path(path).open(newline="", encoding="utf-8-sig") as stream:
        reader = csv.DictReader(stream)
        if not reader.fieldnames or not REQUIRED.issubset(reader.fieldnames):
            raise ValueError(f"{path}: missing required benchmark columns")
        rows = list(reader)
    if len(rows) < 5:
        raise ValueError(f"{path}: need at least five five-second samples")
    totals = {"elapsed_s": 0.0, "frames": 0}
    weighted = {"average_render_submit_ms": 0.0,
                "average_swap_wait_ms": 0.0}
    for row in rows:
        values = {key: float(row[key]) for key in REQUIRED}
        if not all(math.isfinite(value) for value in values.values()):
            raise ValueError(f"{path}: non-finite benchmark value")
        if values["elapsed_s"] <= 0 or values["frames"] <= 0 or values["average_fps"] <= 0:
            raise ValueError(f"{path}: invalid elapsed time, frame count, or FPS")
        if not values["frames"].is_integer():
            raise ValueError(f"{path}: fractional frame count")
        # Each interval reports milliseconds per frame, even when FPS varies.
        for key in weighted:
            if values[key] < 0:
                raise ValueError(f"{path}: negative timing")
            weighted[key] += values["frames"] * values[key]
        totals["elapsed_s"] += values["elapsed_s"]
        totals["frames"] += int(values["frames"])
    if totals["elapsed_s"] < 24 or totals["frames"] < 50:
        raise ValueError(f"{path}: benchmark shorter than 24 seconds or 50 frames")
    result = {
        "samples": len(rows),
        "elapsed_seconds": round(totals["elapsed_s"], 3),
        "frames": totals["frames"],
        "weighted_average_fps": round(totals["frames"] / totals["elapsed_s"], 3),
    }
    for key, value in weighted.items():
        result[key] = round(value / totals["frames"], 3)
    return result


def read_context(path, expected_cache):
    text = Path(path).read_text(encoding="utf-8-sig")
    required = {
        "FPS_BENCHMARK_DEVICE:": None,
        "FPS_BENCHMARK_CONTEXT:": None,
        "FPS_BENCHMARK_WALL_CACHE:": expected_cache,
    }
    found = {}
    for line in text.splitlines():
        for prefix in required:
            if line.startswith(prefix):
                if prefix in found:
                    raise ValueError(f"{path}: duplicate benchmark evidence: {prefix}")
                value = line[len(prefix):].strip()
                if not value:
                    raise ValueError(f"{path}: empty benchmark evidence: {prefix}")
                found[prefix] = line.strip()
    if set(found) != set(required):
        raise ValueError(f"{path}: missing device, context, or cache-mode evidence")
    if found["FPS_BENCHMARK_WALL_CACHE:"].split(":", 1)[1].strip() != expected_cache:
        raise ValueError(f"{path}: wrong wall-cache mode")
    return found


def compare(baseline_csv, cached_csv, baseline_log, cached_log):
    baseline_context = read_context(baseline_log, "disabled")
    cached_context = read_context(cached_log, "enabled")
    for key in ("FPS_BENCHMARK_DEVICE:", "FPS_BENCHMARK_CONTEXT:"):
        if baseline_context[key] != cached_context[key]:
            raise ValueError(f"runs are not comparable: {key} differs")
    baseline = read_csv(baseline_csv)
    cached = read_csv(cached_csv)
    def pct(before, after):
        return round((after / before - 1.0) * 100.0, 2) if before else None
    return {
        "comparison": "matching device and starting context; identical gameplay workload is not verified",
        "wall_cache": {"baseline": "disabled", "candidate": "enabled"},
        "baseline": baseline,
        "cached": cached,
        "change_percent": {
            "weighted_average_fps": pct(baseline["weighted_average_fps"], cached["weighted_average_fps"]),
            "average_render_submit_ms": pct(baseline["average_render_submit_ms"], cached["average_render_submit_ms"]),
            "average_swap_wait_ms": pct(baseline["average_swap_wait_ms"], cached["average_swap_wait_ms"]),
        },
        "interpretation": "Measurement only. Do not enable the cache by default unless visual and gameplay regression checks also pass.",
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline_csv", type=Path)
    parser.add_argument("cached_csv", type=Path)
    parser.add_argument("baseline_log", type=Path)
    parser.add_argument("cached_log", type=Path)
    parser.add_argument("--json-output", type=Path, required=True)
    args = parser.parse_args()
    result = compare(args.baseline_csv, args.cached_csv, args.baseline_log, args.cached_log)
    args.json_output.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, TypeError, KeyError, csv.Error) as exc:
        raise SystemExit(f"FAIL: {exc}")
