"""Measure visible decoration in fixed-pose triples, excluding the HUD."""
import csv
import json
import statistics
import struct
import subprocess
import sys
from pathlib import Path


def crop(path):
    data = path.read_bytes()
    offset = struct.unpack_from('<I', data, 10)[0]
    w, h, _, bits = struct.unpack_from('<iiHH', data, 18)
    if data[:2] != b'BM' or bits != 24 or w < 320 or h < 240:
        raise ValueError(f'Unsupported BMP {path}')
    stride = (3*w+3) & ~3
    if len(data) < offset+stride*h:
        raise ValueError(f'Truncated BMP {path}')
    return b''.join(data[offset+y*stride:offset+y*stride+w*3]
                    for y in range(h//3, 9*h//10))


def changed(a, b):
    if len(a) != len(b):
        raise ValueError('Mismatched captures')
    return sum(abs(x-y) >= 8 for x, y in zip(a, b))/len(a)


def gallery(folder, indices=range(0, 32, 8)):
    # Four headings per row, level above upward. Keep original BMPs for inspection.
    import zlib
    def chunk(tag, data):
        return (struct.pack('>I', len(data)) + tag + data +
                struct.pack('>I', zlib.crc32(tag+data)))
    width, height = 480, 270
    pixels = bytearray()
    for pitch in (0, 32):
        frames = [(folder/f'pitch{pitch}.csv-{i}-normal.bmp').read_bytes()
                  for i in indices]
        tiles = []
        for data in frames:
            offset = struct.unpack_from('<I', data, 10)[0]
            w, h = struct.unpack_from('<ii', data, 18)
            scale = min(width/w, height/h)
            tw, th = max(1, round(w*scale)), max(1, round(h*scale))
            tile = bytearray(width*height*3)
            stride = (3*w+3) & ~3
            columns = [3*(x*w//tw) for x in range(tw)]
            for y in range(th):
                row = offset+(h-1-y*h//th)*stride
                start = 3*((y+(height-th)//2)*width+(width-tw)//2)
                tile[start:start+3*tw] = b''.join(data[row+x:row+x+3][::-1] for x in columns)
            tiles.append(tile)
        for y in range(height):
            pixels.append(0)
            for tile in tiles:
                pixels.extend(tile[3*y*width:3*(y+1)*width])
    header = struct.pack('>2I5B', width*4, height*2, 8, 2, 0, 0, 0)
    (folder/'cathedral.png').write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR', header)
        +chunk(b'IDAT', zlib.compress(pixels))+chunk(b'IEND', b''))


def main(exe, folder, quick=False):
    frames = 8 if quick else 32
    indices = range(0, frames, frames//4)
    folder.mkdir(parents=True, exist_ok=False)
    results = []
    for pitch in (0, 32):
        path = folder / f'pitch{pitch}.csv'
        args = [exe, '--seed', '18484', '--cathedral-sweep', '--capture-pitch-deg',
                str(pitch), '--regression-frames', str(frames), '--regression-csv', path]
        if quick:
            args.append('--quick-sweep')
        run = subprocess.run(args, capture_output=True, timeout=360)
        path.with_suffix('.log').write_bytes(run.stdout+run.stderr)
        print(run.stderr.decode(errors='replace'), flush=True)
        run.check_returncode()
        with path.open() as stream:
            rows = list(csv.DictReader(stream))
        if [int(r['frame']) for r in rows] != [i for i in range(frames) if i not in indices]:
            raise ValueError('Incomplete timing data')
        median = None if quick else statistics.median(float(r['frame_ms']) for r in rows)
        with Path(str(path)+'.pairs').open() as stream:
            pairs = [list(map(int, row)) for row in csv.reader(stream)]
        if [row[0] for row in pairs] != list(indices):
            raise ValueError('Missing reference renders')
        views = []
        for i in indices:
            a, b, c = [crop(Path(f'{path}-{i}-{name}.bmp'))
                       for name in ('normal', 'control', 'restored')]
            _, fast, baseline, primitives, expected = pairs[i//indices.step]
            same = (Path(f'{path}-{i}-normal.bmp').read_bytes() ==
                    Path(f'{path}-{i}-reference.bmp').read_bytes())
            delta, drift = changed(a, b), changed(a, c)
            views.append(dict(yaw=i*360//frames, identical=same, submissions=fast,
                              reference_submissions=baseline, primitives=primitives,
                              reference_primitives=expected, changed=delta, drift=drift,
                              visible=delta >= .001 and drift <= delta*.1))
        results.append(dict(pitch=pitch, median_frame_ms=median, views=views))
        if quick:
            results[-1]['mode'] = 'quick-visual-only'
        print(results[-1], flush=True)
    (folder/'summary.json').write_text(json.dumps(results, indent=2))
    gallery(folder, indices)
    if any(not v['identical'] or v['submissions'] > v['reference_submissions']
           or v['primitives'] != v['reference_primitives']
           for group in results for v in group['views']):
        raise SystemExit('Renderer mismatch or submission regression')
    if any(sum(v['visible'] for v in group['views']) < 2 for group in results):
        raise SystemExit('Insufficient repeatable architecture contribution')


if __name__ == '__main__':
    if len(sys.argv) not in (3, 4) or sys.argv[3:] not in ([], ['--quick'], ['--full']):
        raise SystemExit('Usage: cathedral_sweep.py EXE FOLDER [--quick|--full]')
    main(Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve(), sys.argv[3:] == ['--quick'])
