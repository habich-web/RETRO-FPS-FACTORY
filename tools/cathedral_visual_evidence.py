#!/usr/bin/env python3
"""Build an actual screenshot gallery and measurable visual evidence using only Python stdlib.

Never infers that changed pixels mean improved quality.
"""
import argparse, hashlib, json, struct
from pathlib import Path

NAMES=[f'cathedral_view_seed18484_room{room}_yaw{yaw}.bmp' for room in (27,39) for yaw in (0,90,180,270)]

def read_bmp(path):
 b=path.read_bytes()
 if len(b)<54 or b[:2]!=b'BM': raise ValueError('Invalid BMP: '+str(path))
 offset=struct.unpack_from('<I',b,10)[0]
 w,h=struct.unpack_from('<ii',b,18)
 depth=struct.unpack_from('<H',b,28)[0]; compression=struct.unpack_from('<I',b,30)[0]
 if w<=0 or h==0 or depth!=24 or compression: raise ValueError('Requires uncompressed 24-bit BMP')
 stride=(w*3+3)//4*4
 if offset+stride*abs(h)>len(b): raise ValueError('Truncated BMP')
 rows=[b[offset+i*stride:offset+i*stride+w*3] for i in range(abs(h))]
 if h>0: rows.reverse()
 return w,abs(h),rows

def gallery(images,path):
 # 4 columns x 2 rows, each 320x180; no external dependencies
 cw,ch=320,180; width,height=cw*4,ch*2
 stride=(width*3+3)//4*4
 rows=[bytearray(stride) for _ in range(height)]
 for n,(w,h,src) in enumerate(images):
  col=n%4; row=n//4
  for y in range(ch):
   sy=min(h-1,y*h//ch)
   dest=rows[row*ch+y]
   for x in range(cw):
    sx=min(w-1,x*w//cw)
    dest[(col*cw+x)*3:(col*cw+x)*3+3]=src[sy][sx*3:sx*3+3]
 raw=b''.join(reversed(rows))
 header=bytearray(54)
 struct.pack_into('<2sIHHI',header,0,b'BM',54+len(raw),0,0,54)
 struct.pack_into('<IiiHHIIiiII',header,14,40,width,height,1,24,0,len(raw),2835,2835,0,0)
 path.write_bytes(header+raw)

def run(reports,baseline=None):
 evidence={'status':'INCOMPLETE','visual_approval':'NOT_VERIFIED',
 'warning':'Automated pixel metrics are not visual-quality approval.',
 'views':[],'baseline_status':'NOT_PROVIDED','comparison':[]}
 images=[];errors=[]
 for name in NAMES:
  f=reports/name
  try:
   w,h,rows=read_bmp(f)
   images.append((w,h,rows))
   # Estimate overall illumination, dominant channel, and flatness from actual rendered pixels.
   # Sampled at fixed stride for deterministic, fast operation.
   samples=[row[x:x+3] for row in rows[::8] for x in range(0,len(row),24)]
   mean=[round(sum(pixel[c] for pixel in samples)/len(samples),2) for c in range(3)]
   flat=round(len(set(tuple(pixel) for pixel in samples))/len(samples),4)
   evidence['views'].append({'image':name,'width':w,'height':h,'sha256':hashlib.sha256(f.read_bytes()).hexdigest(),
     'mean_bgr':mean,'unique_sample_color_fraction':flat})
  except (OSError,ValueError) as exc:errors.append(str(exc))
 if len(images)==8:
  gallery(images,reports/'cathedral_visual_contact_sheet.bmp')
  evidence['status']='CAPTURED'
 if baseline:
  base=Path(baseline)
  if base.is_dir():
   evidence['baseline_status']='COMPARED'
   for idx,name in enumerate(NAMES):
    try:
     w,h,old=read_bmp(base/name)
     w2,h2,new=images[idx]
     if (w,h)!=(w2,h2):raise ValueError('Resolution differs')
     total=sum(abs(a-b) for r1,r2 in zip(old,new) for a,b in zip(r1,r2))
     evidence['comparison'].append({'image':name,'mean_absolute_channel_difference':round(total/(w*h*3),3)})
    except (OSError,ValueError,IndexError) as exc:errors.append('Baseline '+name+': '+str(exc))
  else:errors.append('Baseline directory not found')
 evidence['errors']=errors
 (reports/'cathedral_visual_evidence.json').write_text(json.dumps(evidence,indent=2)+'\n')
 return 0 if not errors else 2

if __name__=='__main__':
 a=argparse.ArgumentParser();a.add_argument('--reports',type=Path,default=Path('reports'));a.add_argument('--baseline',type=Path)
 args=a.parse_args();raise SystemExit(run(args.reports,args.baseline))
