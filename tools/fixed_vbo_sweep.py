"""Compare CPU arrays with GPU-resident wall buffers on the same Windows executable.
Run with Python 3: python tools/fixed_vbo_sweep.py path/to/retro_fps_sector_demo.exe new-report-directory
Evidence concerns rendering only. Visual equivalence and hardware acceleration are not certified.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import statistics
import subprocess

from fixed_cache_sweep import FRAMES, compare, parse

ORDER = ("cpu", "gpu", "gpu", "cpu")
PREFIX = "WALL_VBO_MEASURED:"

def telemetry(log, gpu):
    lines = [line for line in log.splitlines() if line.startswith(PREFIX)]
    if not gpu:
        if lines or "WALL_VBO_TOTAL_INCLUDING_WARMUP:" in log:
            raise ValueError("GPU active in CPU baseline")
        return None
    pattern = PREFIX + r" batches=(\d+) hits=(\d+) uploaded_bytes=(\d+) buffers=(\d+) fallbacks=(\d+)"
    match = re.fullmatch(pattern, lines[0]) if len(lines) == 1 else None
    if not match:
        raise ValueError("Missing or duplicate measured GPU telemetry")
    data = dict(zip(("batches", "hits", "uploaded_bytes", "buffers", "fallbacks"), map(int, match.groups())))
    if not (0 < data["hits"] <= data["batches"] and 0 < data["buffers"] <= 8192
            and 0 <= data["uploaded_bytes"] <= 64 * 1024 * 1024):
        raise ValueError("GPU cache inactive or invalid")
    return data

def summarize(runs, counters, digest):
    if len(counters) != 4 or any((item is None) != (mode == "cpu") for item, mode in zip(counters, ORDER)):
        raise ValueError("GPU telemetry does not match run order")
    stats = compare(runs)
    stats["cache_order"] = list(ORDER)
    stats["executable_sha256"] = digest
    stats["device"], stats["context"], counts = runs[0][0]
    stats["architecture_counts"] = counts
    renderer = str(stats["device"]).casefold()
    stats["software_renderer_detected"] = any(marker in renderer for marker in ("llvmpipe", "softpipe", "gdi generic", "swiftshader", "software rasterizer"))
    stats["gpu_telemetry"] = counters
    # A hybrid GPU/CPU run can be faster while still falling back frequently.
    # Report the share of attempted submissions that fell back, not a GPU utilization claim.
    stats["gpu_fallback_percent"] = [
        None if item is None else round(100 * item["fallbacks"] / (item["batches"] + item["fallbacks"]), 3)
        for item in counters
    ]
    stats["median_frame_ms"] = [statistics.median(times) for _, times in runs]
    stats["p95_frame_ms"] = [sorted(times)[(95 * len(times) + 99) // 100 - 1] for _, times in runs]
    stats["p99_frame_ms"] = [sorted(times)[(99 * len(times) + 99) // 100 - 1] for _, times in runs]
    stats["max_frame_ms"] = [max(times) for _, times in runs]
    stats["status"] = "NOT_VERIFIED"
    stats["visual_equivalence_verified"] = False
    stats["promotion_authorized"] = False
    return stats

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    exe = args.executable.resolve(strict=True)
    digest = hashlib.sha256(exe.read_bytes()).hexdigest()
    args.output.mkdir(parents=True, exist_ok=False)
    folder = args.output.resolve()
    runs, counters = [], []
    for index, mode in enumerate(ORDER):
        if hashlib.sha256(exe.read_bytes()).hexdigest() != digest:
            raise ValueError("Executable changed during comparison")
        print(f"Rotation {index + 1}/4: {mode}", flush=True)
        path = folder / f"{index}-{mode}.csv"
        env = {k: v for k, v in os.environ.items() if not k.upper().startswith("RETRO_FPS_")}
        env["RETRO_FPS_CACHED_WALL_ARRAYS" if mode == "cpu" else "RETRO_FPS_WALL_VBO"] = "1"
        result = subprocess.run([str(exe), "--seed", "18484", "--regression-frames", str(FRAMES),
                                 "--regression-csv", str(path)], cwd=exe.parent, env=env,
                                timeout=300, capture_output=True)
        (folder / f"{index}-{mode}.log").write_bytes(result.stderr)
        (folder / f"{index}-{mode}.stdout.log").write_bytes(result.stdout)
        result.check_returncode()
        if hashlib.sha256(exe.read_bytes()).hexdigest() != digest:
            raise ValueError("Executable changed during comparison")
        log = result.stderr.decode(errors="replace")
        runs.append(parse(path, log, mode == "cpu"))
        counters.append(telemetry(log, mode == "gpu"))
    if hashlib.sha256(exe.read_bytes()).hexdigest() != digest:
        raise ValueError("Executable changed during comparison")
    report = summarize(runs, counters, digest)
    (folder / "fixed_vbo_sweep.json").write_text(json.dumps(report, indent=2, allow_nan=False) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2, allow_nan=False))

if __name__ == "__main__":
    main()
