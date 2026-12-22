"""Verify the benchmark CSV, summary and per-frame evidence belong together."""
import json
import math
import re
import sys
import time
from pathlib import Path

from summarize_fps_benchmark import summarize
from verify_auto_fps import verify

PREFIX = "FPS_FRAME_DISTRIBUTION:"
REPORT = re.compile(
    r"FPS_FRAME_DISTRIBUTION: frames=([1-9][0-9]{0,5}) "
    r"median_ms=([0-9]+\.[0-9]{6}) p95_ms=([0-9]+\.[0-9]{6}) "
    r"one_percent_low_fps=(unavailable|[0-9]+\.[0-9]{6})"
    r"(?: slowest_frames=([1-9][0-9]{0,5}))?"
)


def parse_distribution(text):
    match = REPORT.fullmatch(text)
    if not match:
        raise ValueError("invalid or duplicate frame distribution")
    frames = int(match[1])
    median, p95 = float(match[2]), float(match[3])
    if not (frames <= 131072 and 0 < median <= p95 and math.isfinite(p95)):
        raise ValueError("invalid frame count or timing values")
    if frames < 100:
        if match[4] != "unavailable" or match[5] is not None:
            raise ValueError("invalid small-sample FPS distribution")
    elif (match[4] == "unavailable" or not 0 < float(match[4]) < math.inf
          or match[5] is None or int(match[5]) != (frames + 99) // 100):
        raise ValueError("invalid slow-frame distribution")
    return frames


def validate(reports, *, extract=False, now=None):
    now = time.time() if now is None else now
    csv_path = reports / "retro_fps_sector_fps.csv"
    log = reports / "fps_benchmark_stdout.log"
    summary = reports / "fps_summary.json"
    distribution = reports / "fps_frame_distribution.txt"
    samples, csv_frames, _ = verify(csv_path, now=now)
    for path in (log, summary) if extract else (log, summary, distribution):
        if not path.is_file() or not 0 <= now - path.stat().st_mtime <= 180:
            raise ValueError(f"missing or stale {path.name}")
    log_lines = [line for line in log.read_text(encoding="utf-8-sig", errors="replace").splitlines()
                 if line.startswith(PREFIX)]
    if len(log_lines) != 1:
        raise ValueError("expected exactly one distribution in the benchmark log")
    report_line = log_lines[0]
    if not extract and distribution.read_text(encoding="utf-8-sig").splitlines() != log_lines:
        raise ValueError("frame distribution differs from the benchmark log")
    frames = parse_distribution(report_line)
    summary_data = json.loads(summary.read_text(encoding="utf-8-sig"))
    if not isinstance(summary_data, dict) or type(summary_data.get("frames")) is not int:
        raise ValueError("invalid frame count in FPS summary")
    if not frames == csv_frames == summary_data["frames"]:
        raise ValueError(
            f"frame count mismatch: distribution={frames}, CSV={csv_frames}, "
            f"summary={summary_data['frames']}"
        )
    if summary_data != summarize(csv_path) or summary_data["samples"] != samples:
        raise ValueError("FPS summary differs from the benchmark CSV")
    if extract:
        distribution.write_text(report_line + "\n", encoding="utf-8")
    return samples, frames


if __name__ == "__main__":
    try:
        samples, frames = validate(Path(sys.argv[1]), extract=True)
    except (OSError, ValueError, TypeError, KeyError, IndexError, OverflowError) as exc:
        sys.exit(f"FAIL: {exc}")
    print(f"PASS: {frames} frames agree across distribution, CSV and summary ({samples} samples)")
