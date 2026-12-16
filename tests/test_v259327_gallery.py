from pathlib import Path
import subprocess,struct,tempfile,sys
root=Path(__file__).resolve().parents[1]
source=(root/'engine/src/sector_demo.cpp').read_text()
assert 'cathedralBay?2.15:3.65' in source
assert 'wallMid+inward*(1.30/inwardLength)' in source
script=(root/'tools/commands/QUICK_CATHEDRAL_SCREENSHOT.bat').read_text()
assert 'cathedral_room27_gap_sweep.bmp' in script
assert 'cathedral_room39_gap_sweep.bmp' in script
with tempfile.TemporaryDirectory() as tmp:
 p=Path(tmp)/'cathedral_quick_latest.bmp'
 w,h=2,2;pix=b'\x00'*16
 header=bytearray(54);header[:2]=b'BM'
 struct.pack_into('<I',header,2,54+len(pix));struct.pack_into('<I',header,10,54)
 struct.pack_into('<I',header,14,40);struct.pack_into('<ii',header,18,w,h)
 struct.pack_into('<HH',header,26,1,24)
 p.write_bytes(header+pix)
 subprocess.run([sys.executable,str(root/'tools/cathedral_quick_gallery.py'),tmp],check=True)
 assert (Path(tmp)/'cathedral_gallery.bmp').exists()
print('PASS v2.59.327 gateway and gallery')
