import io
import json
import struct
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from measure_architecture_ab import pixels, measure
from package_architecture_ab import package


def bmp(rgb):
    width, height = 2, 1
    row = b''.join(bytes(c[::-1]) for c in rgb) + b'\0\0'
    hdr = bytearray(54)
    hdr[:2] = b'BM'; struct.pack_into('<I', hdr, 2, 54 + len(row))
    struct.pack_into('<I', hdr, 10, 54); struct.pack_into('<I', hdr, 14, 40)
    struct.pack_into('<iiHHI', hdr, 18, width, height, 1, 24, 0)
    return bytes(hdr) + row


class MetricsTest(unittest.TestCase):
    def test_exact_pixel_change_and_bundle(self):
        with tempfile.TemporaryDirectory() as d:
            p = Path(d)
            for mode, colors in [('normal', [(255,0,0),(0,0,0)]), ('hidden', [(0,0,0),(0,0,0)])]:
                with zipfile.ZipFile(p / f'architecture_ab_{mode}.zip', 'w') as z:
                    z.writestr('captures/room27.bmp', bmp(colors))
            target = package(p)
            with zipfile.ZipFile(target) as z:
                result = json.loads(z.read('ARCHITECTURE_AB_VISIBILITY.json'))
            self.assertEqual(result['matched_captures'], 1)
            self.assertEqual(result['captures'][0]['changed_pixels'], 1)
            self.assertEqual(result['captures'][0]['changed_percent'], 50)
            self.assertIsNone(zipfile.ZipFile(target).testzip())

    def test_reject_truncated(self):
        with self.assertRaises(ValueError): pixels(b'BM')

if __name__ == '__main__': unittest.main()
