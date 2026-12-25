"""Compare fixed-camera render times in ABBA order. No gameplay FPS claim."""
import csv
import hashlib
import json
import math
import os
from pathlib import Path
import re
import subprocess
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
GAME = ROOT / "dist" / "RetroFPS"
FRAMES = 360


def parse(path, log, cached, *, vbo=False):
    def single(prefix):
        lines = [line for line in log.splitlines() if line.startswith(prefix)]
        if len(lines) != 1:
            raise ValueError(f"Expected one {prefix}")
        return lines[0]

    device = single("FPS_BENCHMARK_DEVICE:")
    context = single("FPS_BENCHMARK_CONTEXT:")
    required = {"mode=fixed-regression", "seed=18484", "size_known=1",
                "swap_known=1", "swap_interval=0"}
    if not required.issubset(context.split()):
        raise ValueError("Unexpected camera mode, seed or display settings")
    prefix = "CACHED_WALL_ARRAY_SWEEP:"
    if cached:
        if not re.fullmatch(prefix + (r" batches=0" if vbo else r" batches=[1-9]\d*"), single(prefix)):
            raise ValueError("No cached batches")
    elif prefix in log:
        raise ValueError("Cache active during baseline")
    with path.open(newline="", encoding="utf-8-sig") as stream:
        rows = list(csv.DictReader(stream))
    if len(rows) != FRAMES:
        raise ValueError("Incomplete rotation")
    counts, times = [], []
    for frame, row in enumerate(rows):
        width, height = int(row["width"]), int(row["height"])
        ms = float(row["frame_ms"])
        count = int(row["architectural_primitives"])
        if (int(row["frame"]) != frame or int(row["seed"]) != 18484
                or min(width, height) <= 0 or count < 0
                or f"drawable={width}x{height}" not in context.split()
                or not math.isfinite(ms) or ms <= 0):
            raise ValueError(f"Invalid frame {frame}")
        counts.append(count)
        times.append(ms)
    if not any(counts):
        raise ValueError("Missing architecture")
    return (device, context, counts), times


def compare(runs):
    if len(runs) != 4 or any(key != runs[0][0] for key, _ in runs):
        raise ValueError("Device, camera or per-frame geometry mismatch")
    if any(len(times) != FRAMES or any(not math.isfinite(ms) or ms <= 0 for ms in times)
           for _, times in runs):
        raise ValueError("Invalid timing series")
    totals = [sum(times) for _, times in runs]
    if not all(math.isfinite(total) for total in totals) or not math.isfinite(totals[0] + totals[3]) or not math.isfinite(totals[1] + totals[2]):
        raise ValueError("Timing total overflow")
    off, on = totals[0] + totals[3], totals[1] + totals[2]
    change = 100 * (on / off - 1)
    if not math.isfinite(change):
        raise ValueError("Nonfinite timing change")
    return {"mode": "fixed camera, rendering only", "frames_per_run": FRAMES,
            "cache_order": ["off", "on", "on", "off"],
            "run_ms": totals, "baseline_ms_per_frame": off / (2 * FRAMES),
            "cached_ms_per_frame": on / (2 * FRAMES),
            "frame_time_change_percent": round(change, 2)}


def main():
    report = ROOT / "reports" / "fixed_cache_sweep.json"
    report.parent.mkdir(exist_ok=True)
    report.unlink(missing_ok=True)
    executable = GAME / "retro_fps_sector_demo.exe"
    def executable_hash():
        with executable.open("rb") as stream:
            digest = hashlib.sha256()
            for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                digest.update(chunk)
            return digest.hexdigest()
    identity = executable_hash()
    runs = []
    with TemporaryDirectory() as folder:
        for index, cached in enumerate((False, True, True, False)):
            print(f"Rotation {index + 1}/4, cache={cached}", flush=True)
            path = Path(folder) / f"{index}.csv"
            env = {k: v for k, v in os.environ.items()
                   if not k.upper().startswith("RETRO_FPS_")}
            if cached:
                env["RETRO_FPS_CACHED_WALL_ARRAYS"] = "1"
            result = subprocess.run(
                [str(GAME / "retro_fps_sector_demo.exe"), "--seed", "18484",
                 "--regression-frames", str(FRAMES), "--regression-csv", str(path)],
                cwd=GAME, env=env, check=True, timeout=300, capture_output=True)
            if executable_hash() != identity:
                raise ValueError("Benchmark executable changed during measurement")
            runs.append(parse(path, result.stderr.decode(errors="replace"), cached))
    if executable_hash() != identity:
        raise ValueError("Benchmark executable changed during measurement")
    summary = compare(runs)
    summary["executable_sha256"] = identity
    summary["device"] = runs[0][0][0]
    summary["context"] = runs[0][0][1]
    output = json.dumps(summary, indent=2)
    report.write_text(output + "\n", encoding="utf-8")
    print(output)


if __name__ == "__main__":
    main()
