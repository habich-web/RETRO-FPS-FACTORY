"""Measure actual screen-space change in matched uncompressed BMP captures.
No approval is inferred from pixel differences alone.
"""
import io
import json
import struct
import zipfile
from pathlib import Path


def pixels(blob):
    if blob[:2] != b'BM' or len(blob) < 54:
        raise ValueError('not a BMP')
    offset = struct.unpack_from('<I', blob, 10)[0]
    width, height, planes, depth, compression = struct.unpack_from('<iiHHI', blob, 18)
    if width <= 0 or height == 0 or abs(height) > 8192 or width > 8192 or planes != 1 or depth not in (24, 32) or compression != 0:
        raise ValueError('unsupported BMP format')
    height = abs(height)
    stride = ((width * depth + 31) // 32) * 4
    if offset + stride * height > len(blob):
        raise ValueError('truncated BMP')
    bpp = depth // 8
    rows = []
    for y in range(height):
        row = blob[offset + y * stride:offset + y * stride + width * bpp]
        rows.append([tuple(row[x:x + 3]) for x in range(0, len(row), bpp)])
    return width, height, rows


def collect(zip_bytes):
    with zipfile.ZipFile(io.BytesIO(zip_bytes)) as z:
        return {Path(name).name.lower(): z.read(name) for name in z.namelist() if name.lower().endswith('.bmp') and not name.endswith('/')}


def measure(bundle):
    with zipfile.ZipFile(bundle) as outer:
        normal = collect(outer.read('architecture_ab_normal.zip'))
        hidden = collect(outer.read('architecture_ab_hidden.zip'))
    results = []
    for name in sorted(normal.keys() & hidden.keys()):
        try:
            w, h, a = pixels(normal[name]); w2, h2, b = pixels(hidden[name])
            if (w, h) != (w2, h2):
                results.append({'image': name, 'status': 'size_mismatch'}); continue
            changed = sum(px != py for row_a, row_b in zip(a, b) for px, py in zip(row_a, row_b))
            results.append({'image': name, 'status': 'measured', 'changed_pixels': changed,
                            'total_pixels': w*h, 'changed_percent': round(100*changed/(w*h), 5)})
        except ValueError as exc:
            results.append({'image': name, 'status': 'unsupported', 'reason': str(exc)})
    return {'matched_captures': len(results), 'normal_bmp_count': len(normal),
            'hidden_bmp_count': len(hidden), 'captures': results,
            'interpretation': 'Pixel differences measure contribution, not visual quality or architectural correctness.'}


def main():
    import argparse
    p = argparse.ArgumentParser(); p.add_argument('bundle', type=Path)
    args = p.parse_args()
    result = measure(args.bundle)
    target = args.bundle.parent / 'ARCHITECTURE_AB_VISIBILITY.json'
    target.write_text(json.dumps(result, indent=2), encoding='utf-8')
    print('A/B VISIBILITY:', result['matched_captures'], 'matched BMPs; report:', target)
    if not result['matched_captures']:
        print('WARNING: no matching BMP captures; visual comparison remains unverified')

if __name__ == '__main__':
    main()
