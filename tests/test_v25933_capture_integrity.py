from pathlib import Path
import tempfile,struct,importlib.util
root=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('capture',root/'tools/capture_cathedral_views.py')
m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'frame.bmp'
 assert not m.valid_bmp(p)
 p.write_bytes(b'BM'+b'\x00'*52)
 assert not m.valid_bmp(p)
 h=bytearray(54);h[:2]=b'BM';struct.pack_into('<I',h,2,54);struct.pack_into('<ii',h,18,1,1)
 p.write_bytes(h)
 assert m.valid_bmp(p)
assert 'target.unlink()' in (root/'tools/capture_cathedral_views.py').read_text()
print('PASS: BMP structural validation and stale capture removal')
