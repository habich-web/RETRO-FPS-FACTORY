"""Produce a compact BMP contact sheet from successful captures only (stdlib)."""
from pathlib import Path
import struct,sys,math
folder=Path(sys.argv[1])
names=['cathedral_quick_latest.bmp','cathedral_room27_reverse.bmp','cathedral_room39_forward.bmp','cathedral_room39_reverse.bmp','cathedral_room27_junction.bmp','cathedral_room39_junction.bmp','cathedral_room27_junction_close.bmp','cathedral_room39_junction_close.bmp','cathedral_room27_gap_sweep.bmp','cathedral_room39_gap_sweep.bmp']
def read(path):
 data=path.read_bytes()
 if data[:2]!=b'BM':raise ValueError('not BMP: '+str(path))
 off=struct.unpack_from('<I',data,10)[0]
 w,h=struct.unpack_from('<ii',data,18)
 bpp=struct.unpack_from('<H',data,28)[0]
 compression=struct.unpack_from('<I',data,30)[0]
 if bpp!=24 or compression!=0 or w<=0 or h==0:raise ValueError('expected uncompressed 24-bit BMP: '+str(path))
 stride=(w*3+3)&~3
 rows=[data[off+i*stride:off+i*stride+w*3] for i in range(abs(h))]
 return w,abs(h),rows if h>0 else rows[::-1]
images=[]
for name in names:
 path=folder/name
 if not path.exists():
  print('SKIP MISSING:',name)
  continue
 try:images.append((name,read(path)))
 except (ValueError,IndexError,struct.error) as exc:print('SKIP INVALID:',name,str(exc))
if not images:raise SystemExit('ERROR: no valid cathedral BMP captures')
w,h=images[0][1][:2]
images=[item for item in images if item[1][:2]==(w,h)]
cols=2; rows_count=math.ceil(len(images)/cols); W=w*cols;H=h*rows_count
stride=(W*3+3)&~3
blank=bytes(w*3)
pixel=bytearray()
for y in range(H):
 band=y//h;row=y%h
 for col in range(cols):
  idx=band*cols+col
  pixel.extend(images[idx][1][2][row] if idx<len(images) else blank)
 pixel.extend(bytes(stride-W*3))
header=bytearray(54);header[:2]=b'BM'
struct.pack_into('<I',header,2,54+len(pixel));struct.pack_into('<I',header,10,54)
struct.pack_into('<I',header,14,40);struct.pack_into('<ii',header,18,W,H)
struct.pack_into('<HH',header,26,1,24);struct.pack_into('<I',header,34,len(pixel))
output=folder/'cathedral_gallery.bmp';output.write_bytes(header+pixel)
print('GALLERY:',output,'captures:',len(images),'of',len(names))
