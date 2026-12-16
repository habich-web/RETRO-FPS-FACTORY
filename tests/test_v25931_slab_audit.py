from pathlib import Path
import sys
import struct
import tempfile
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from white_slab_capture_audit import analyze, collect

def bmp(path, pale):
    w, h = 80, 80
    pitch = (w * 3 + 3) & ~3
    pixels = bytearray(pitch * h)
    for y in range(h):
        for x in range(w):
            val = 195 if pale and 12 <= x < 68 and 12 <= y < 56 else 28
            off = y * pitch + x * 3
            pixels[off:off + 3] = bytes((val, val, val))
    header = bytearray(54)
    header[:2] = b'BM'
    struct.pack_into('<I', header, 2, 54 + len(pixels))
    struct.pack_into('<I', header, 10, 54)
    struct.pack_into('<I', header, 14, 40)
    struct.pack_into('<iiHHI', header, 18, w, h, 1, 24, 0)
    path.write_bytes(header + pixels)

def test_slab_capture():
    with tempfile.TemporaryDirectory() as td:
        td = Path(td)
        pale, dark = td / 'pale.bmp', td / 'dark.bmp'
        bmp(pale, True)
        bmp(dark, False)
        assert analyze(pale)['largest_connected_pale_fraction'] > .1
        assert analyze(dark)['largest_connected_pale_fraction'] == 0
        output = td / 'report.json'
        result = collect([pale, dark], output)
        assert output.is_file() and len(result['captures']) == 2
        assert result['status'] == 'DIAGNOSTIC_ONLY'
        try:
            analyze(td / 'missing.bmp')
        except OSError:
            pass
        else:
            raise AssertionError('missing capture must fail')

if __name__ == '__main__':
    test_slab_capture()
    print('PASS diagnostic pale-surface scan; no visual approval inferred')
