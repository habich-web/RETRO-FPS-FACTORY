#!/usr/bin/env python3
"""Compare cathedral BMP pixels to an explicitly supplied baseline; never grants visual approval."""
import argparse,struct,json,hashlib
from pathlib import Path

def pixels(path):
 b=path.read_bytes()
 if len(b)<54 or b[:2]!=b'BM':raise ValueError('Invalid BMP')
 off=struct.unpack_from('<I',b,10)[0];w,h=struct.unpack_from('<ii',b,18)
 depth=struct.unpack_from('<H',b,28)[0];compression=struct.unpack_from('<I',b,30)[0]
 if w<=0 or not h or depth!=24 or compression!=0:raise ValueError('Requires uncompressed 24-bit BMP')
 stride=((w*3+3)//4)*4
 if off+stride*abs(h)>len(b):raise ValueError('Truncated BMP')
 rows=[b[off+i*stride:off+i*stride+w*3] for i in range(abs(h))]
 if h>0:rows.reverse()
 return w,abs(h),b''.join(rows)

def compare(baseline,current):
 w,h,a=pixels(baseline);w2,h2,b=pixels(current)
 if (w,h)!=(w2,h2):raise ValueError('Capture dimensions differ')
 changed=sum(a[i:i+3]!=b[i:i+3] for i in range(0,len(a),3))
 mean=sum(abs(x-y) for x,y in zip(a,b))/len(a)
 return {'width':w,'height':h,'changed_pixel_fraction':round(changed/(w*h),6),
         'mean_absolute_channel_difference':round(mean,4),
         'baseline_sha256':hashlib.sha256(baseline.read_bytes()).hexdigest(),
         'current_sha256':hashlib.sha256(current.read_bytes()).hexdigest()}

def run(base,now,out):
 results=[];errors=[]
 for p in sorted(now.glob('cathedral_view_*.bmp')):
  old=base/p.name
  if not old.exists():errors.append('Missing baseline: '+p.name);continue
  try:results.append({'file':p.name,**compare(old,p)})
  except (ValueError,OSError) as e:errors.append(p.name+': '+str(e))
 if len(results)!=8:errors.append('Expected exactly 8 matched cathedral views')
 report={'status':'COMPARED' if not errors else 'INCOMPLETE','visual_approval':'NOT_VERIFIED',
         'note':'Pixel differences are evidence, not an automated visual-quality judgment.',
         'comparisons':results,'errors':errors}
 out.parent.mkdir(parents=True,exist_ok=True);out.write_text(json.dumps(report,indent=2)+'\n')
 return 0 if not errors else 1
if __name__=='__main__':
 a=argparse.ArgumentParser();a.add_argument('--baseline',type=Path,required=True);a.add_argument('--current',type=Path,required=True);a.add_argument('--report',type=Path,default=Path('reports/cathedral_visual_comparison.json'))
 x=a.parse_args();raise SystemExit(run(x.baseline,x.current,x.report))
