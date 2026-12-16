#!/usr/bin/env python3
"""Diagnostic-only BMP scan for large flat pale areas. Not a visual approval test."""
import json
import struct
from collections import deque
from pathlib import Path


def analyze(path: Path, stride=4):
    raw = Path(path).read_bytes()
    if len(raw) < 54 or raw[:2] != b'BM':
        raise ValueError('not a BMP')
    offset = struct.unpack_from('<I', raw, 10)[0]
    dib = struct.unpack_from('<I', raw, 14)[0]
    if dib < 40:
        raise ValueError('unsupported BMP header')
    width, height = struct.unpack_from('<ii', raw, 18)
    planes, bpp = struct.unpack_from('<HH', raw, 26)
    compression = struct.unpack_from('<I', raw, 30)[0]
    if width <= 0 or height == 0 or abs(width) > 8192 or abs(height) > 8192 or planes != 1 or bpp != 24 or compression != 0:
        raise ValueError('expected uncompressed 24-bit BMP')
    h = abs(height)
    pitch = ((width * 3 + 3) // 4) * 4
    if offset + pitch * h > len(raw):
        raise ValueError('truncated BMP')
    # Sample interior only; HUD and weapon pixels are excluded as much as possible.
    xs = list(range(width // 10, width * 9 // 10, stride))
    ys = list(range(h // 10, h * 3 // 4, stride))
    grid = []
    for y in ys:
        file_y = y if height > 0 else h - 1 - y
        row = []
        for x in xs:
            p = offset + file_y * pitch + 3 * x
            b, g, r = raw[p:p + 3]
            # White-slab candidate: pale, nearly neutral and low-saturation.
            row.append(min(r, g, b) >= 135 and max(r, g, b) - min(r, g, b) <= 24)
        grid.append(row)
    rows, cols = len(grid), len(xs)
    visited = set()
    largest = 0
    for y in range(rows):
        for x in range(cols):
            if not grid[y][x] or (x, y) in visited:
                continue
            q = deque([(x, y)])
            visited.add((x, y))
            size = 0
            while q:
                cx, cy = q.popleft()
                size += 1
                for nx, ny in ((cx - 1, cy), (cx + 1, cy), (cx, cy - 1), (cx, cy + 1)):
                    if 0 <= nx < cols and 0 <= ny < rows and grid[ny][nx] and (nx, ny) not in visited:
                        visited.add((nx, ny))
                        q.append((nx, ny))
            largest = max(largest, size)
    return {'image': Path(path).name, 'width': width, 'height': h,
            'sample_count': rows * cols, 'pale_pixel_count': sum(map(sum, grid)),
            'largest_connected_pale_fraction': round(largest / max(1, rows * cols), 6),
            'status': 'DIAGNOSTIC_ONLY',
            'limitation': 'Color heuristic can miss tinted slabs or flag legitimate pale surfaces; camera not matched to reported failure.'}


def collect(paths, destination):
    result = {'status': 'DIAGNOSTIC_ONLY', 'captures': []}
    for p in paths:
        try:
            result['captures'].append(analyze(Path(p)))
        except (ValueError, OSError) as e:
            result['captures'].append({'image': Path(p).name, 'error': str(e)})
    Path(destination).write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    return result

if __name__ == '__main__':
    import sys
    if len(sys.argv) < 3:
        raise SystemExit('usage: white_slab_capture_audit.py output.json image.bmp [image.bmp...]')
    import glob
    inputs = [Path(p) for pattern in sys.argv[2:] for p in glob.glob(pattern)]
    print(json.dumps(collect(inputs, sys.argv[1]), indent=2))
