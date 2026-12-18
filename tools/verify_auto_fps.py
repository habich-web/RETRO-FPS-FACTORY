"""Validate unattended real-game benchmark; reject missing/old/short data."""
import csv
import math
import sys
import time
from pathlib import Path

REQUIRED = {'elapsed_s', 'frames', 'average_fps',
            'average_render_submit_ms', 'average_swap_wait_ms'}

def verify(path, now=None):
    now = time.time() if now is None else now
    if not path.is_file() or not 0 <= now-path.stat().st_mtime <= 180:
        raise ValueError('missing or stale FPS CSV')
    with path.open(newline='', encoding='utf-8-sig') as stream:
        rows = list(csv.DictReader(stream))
    if len(rows) < 5 or not REQUIRED.issubset(rows[0]):
        raise ValueError('incomplete benchmark (need >=5 five-second samples)')
    elapsed = []
    frames = []
    for row in rows:
        values = [float(row[key]) for key in REQUIRED]
        if not all(math.isfinite(v) for v in values):
            raise ValueError('nonfinite sample')
        seconds = float(row['elapsed_s'])
        count = int(row['frames'])
        if seconds <= 0 or count <= 0 or float(row['average_fps']) <= 0:
            raise ValueError('non-positive sample')
        if any(float(row[key]) < 0 for key in
               ('average_render_submit_ms', 'average_swap_wait_ms')):
            raise ValueError('negative timing')
        elapsed.append(seconds)
        frames.append(count)
    duration = math.fsum(elapsed)
    total = sum(frames)
    if duration < 24 or total < 50:
        raise ValueError('benchmark too short or invalid')
    return len(rows), total, total/duration

if __name__ == '__main__':
    try:
        samples, frames, fps = verify(Path(sys.argv[1]))
    except (OSError, ValueError, TypeError, KeyError, IndexError, OverflowError) as exc:
        sys.exit(f'FAIL: {exc}')
    print(f'PASS: {samples} samples, {frames} frames, elapsed-time FPS {fps:.2f}')
