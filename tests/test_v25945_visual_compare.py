import importlib.util,tempfile,struct
from pathlib import Path
r=Path(__file__).resolve().parents[1];spec=importlib.util.spec_from_file_location('cmp',r/'tools/compare_cathedral.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
def bmp(color):
 b=bytearray(58);b[:2]=b'BM';struct.pack_into('<I',b,2,58);struct.pack_into('<I',b,10,54);struct.pack_into('<I',b,14,40);struct.pack_into('<ii',b,18,1,1);struct.pack_into('<H',b,26,1);struct.pack_into('<H',b,28,24);b[54:57]=bytes(color);return bytes(b)
with tempfile.TemporaryDirectory() as d:
 p=Path(d);a=p/'a.bmp';b=p/'b.bmp';a.write_bytes(bmp((0,0,0)));b.write_bytes(bmp((255,0,0)))
 result=m.compare(a,b);assert result['changed_pixel_fraction']==1 and result['mean_absolute_channel_difference']==85
 b.write_bytes(b'bad')
 try:m.compare(a,b);assert False
 except ValueError:pass
print('PASS pixel comparator, changed fraction, malformed BMP rejection')
