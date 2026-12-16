"""Validate unattended real-game FPS samples and report time-weighted FPS."""
import csv
import math
import sys
import time
from pathlib import Path

REQUIRED = {'elapsed_s', 'frames', 'average_fps',
            'average_render_submit_ms', 'average_swap_wait_ms'}


def summarize(path, *, now=None, max_age=180):
    path = Path(path)
    if not path.is_file():
        raise ValueError('missing FPS CSV')
    if (time.time() if now is None else now)-path.stat().st_mtime > max_age:
        raise ValueError('stale FPS CSV')
    with path.open(newline='', encoding='utf-8-sig') as source:
        reader = csv.DictReader(source)
        if not reader.fieldnames or not REQUIRED.issubset(reader.fieldnames):
            raise ValueError('incomplete FPS CSV columns')
        rows = list(reader)
    if len(rows) < 5:
        raise ValueError('incomplete benchmark (need >=5 samples)')
    frames = 0
    seconds = 0.0
    for i, row in enumerate(rows, 1):
        try:
            elapsed = float(row['elapsed_s'])
            count = int(row['frames'])
            fps = float(row['average_fps'])
            submit = float(row['average_render_submit_ms'])
            swap = float(row['average_swap_wait_ms'])
        except (ValueError, TypeError, KeyError) as error:
            raise ValueError(f'invalid FPS sample {i}') from error
        if not all(map(math.isfinite, (elapsed, fps, submit, swap))) or (
            elapsed <= 0 or count <= 0 or fps <= 0 or submit < 0 or swap < 0
        ):
            raise ValueError(f'invalid or nonfinite FPS sample {i}')
        frames += count
        seconds += elapsed
    if seconds < 24 or frames < 50:
        raise ValueError('benchmark too short or invalid')
    # Average FPS is total frames / wall-clock sampling time. Weighting each
    # row by its frame count incorrectly over-reports fast parts of a scene.
    return len(rows), frames, seconds, frames / seconds


def main(args=None):
    args = sys.argv[1:] if args is None else args
    if len(args) != 1:
        print('Usage: verify_auto_fps.py FPS.csv', file=sys.stderr)
        return 2
    try:
        samples, frames, seconds, fps = summarize(args[0])
    except (OSError, ValueError) as error:
        print(f'FAIL: {error}', file=sys.stderr)
        return 1
    print(f'PASS: {samples} samples, {frames} frames in {seconds:.1f}s, '
          f'time-weighted FPS {fps:.2f}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
