"""Dependency-free BMP color audit for fixed cathedral captures.

Counts high-saturation green/cyan pixels and optional same-camera RGB changes.
Metrics indicate appearance, not geometry ownership or proof of a repair.
"""
import json
import struct
import sys
from pathlib import Path

NAMES = [
    'cathedral_quick_latest.bmp', 'cathedral_room27_reverse.bmp',
    'cathedral_room39_forward.bmp', 'cathedral_room39_reverse.bmp',
    'cathedral_room27_junction.bmp', 'cathedral_room39_junction.bmp',
    'cathedral_room27_junction_close.bmp', 'cathedral_room39_junction_close.bmp',
    'cathedral_room27_gap_sweep.bmp', 'cathedral_room39_gap_sweep.bmp',
]

def read_bmp(path):
    data = path.read_bytes()
    if len(data) < 54 or data[:2] != b'BM':
        raise ValueError(f'Invalid BMP: {path}')
    off = struct.unpack_from('<I', data, 10)[0]
    w, signed_h = struct.unpack_from('<ii', data, 18)
    bits = struct.unpack_from('<H', data, 28)[0]
    compression = struct.unpack_from('<I', data, 30)[0]
    if w <= 0 or signed_h == 0 or bits != 24 or compression:
        raise ValueError(f'Expected 24-bit uncompressed BMP: {path}')
    h = abs(signed_h)
    stride = (w * 3 + 3) & ~3
    if len(data) < off + stride * h:
        raise ValueError(f'Truncated BMP: {path}')
    return data, off, w, h, stride, signed_h < 0

def audit(path, baseline=None):
    data, off, w, h, stride, top_down = read_bmp(path)
    other = read_bmp(baseline) if baseline and baseline.exists() else None
    if other and (other[2], other[3]) != (w, h):
        raise ValueError(f'Baseline dimensions differ: {baseline}')
    count = green = cyan = changed = 0
    delta_sum = 0
    for y in range(0, h, 3):
        iy = y if top_down else h - 1 - y
        pos = off + iy * stride
        for x in range(0, w, 3):
            p = pos + x * 3
            b, g, r = data[p:p+3]
            count += 1
            if g >= 70 and g > r * 1.32 and g > b * 1.15:
                green += 1
            if b >= 80 and g >= 75 and b > r * 1.35 and g > r * 1.35:
                cyan += 1
            if other:
                od, oo, _, oh, os, otop = other
                op = oo + (y if otop else oh - 1 - y) * os + x * 3
                ob, og, or_ = od[op:op+3]
                diff = abs(b-ob) + abs(g-og) + abs(r-or_)
                delta_sum += diff
                if diff >= 45:
                    changed += 1
    result = {'image': path.name, 'sampled_pixels': count,
              'green_percent': round(100 * green / count, 3),
              'cyan_percent': round(100 * cyan / count, 3)}
    if other:
        result.update({'changed_percent': round(100 * changed / count, 3),
                       'mean_rgb_channel_delta': round(delta_sum / (3 * count), 3)})
    return result

def main(folder, baseline_folder=None):
    folder = Path(folder)
    baseline_folder = Path(baseline_folder) if baseline_folder else None
    results = []
    for name in NAMES:
        path = folder / name
        if not path.exists():
            continue
        baseline = baseline_folder / name if baseline_folder else None
        results.append(audit(path, baseline))
    if not results:
        raise SystemExit('No individual cathedral BMP captures found; gallery alone is insufficient for per-view audit')
    report = {'note': 'Color-based diagnostic only; not proof of geometry repair',
              'views': results}
    output = folder / 'cathedral_visual_audit.json'
    output.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print('VISUAL AUDIT:', output)
    for item in results:
        print(item['image'], 'green=', item['green_percent'], '%',
              'cyan=', item['cyan_percent'], '%',
              'changed=', item.get('changed_percent', 'no baseline'))
    return report

if __name__ == '__main__':
    if len(sys.argv) not in (2, 3):
        raise SystemExit('Usage: python cathedral_visual_audit.py CAPTURE_DIR [BASELINE_DIR]')
    main(*sys.argv[1:])
