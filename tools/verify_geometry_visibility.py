#!/usr/bin/env python3
"""Compare true scene-geometry probes to an identical control camera."""
import argparse,hashlib,json,os,struct,subprocess
from pathlib import Path

def bmp(path):
 b=path.read_bytes()
 if len(b)<54 or b[:2]!=b'BM':raise ValueError('invalid BMP '+str(path))
 off=struct.unpack_from('<I',b,10)[0];w,h=struct.unpack_from('<ii',b,18);bits=struct.unpack_from('<H',b,28)[0]
 if w<=0 or h==0 or bits not in (24,32):raise ValueError('unsupported BMP')
 stride=((w*(bits//8)+3)//4)*4
 if len(b)<off+stride*abs(h):raise ValueError('truncated BMP')
 return w,abs(h),bits,b[off:off+stride*abs(h)],stride

def compare(a,b,kind):
 w,h,bits,x,stride=bmp(a);wb,hb,bb,y,ss=bmp(b)
 if (w,h,bits,stride)!=(wb,hb,bb,ss):raise ValueError('capture formats differ')
 n=bits//8;changed=colored=0
 for row in range(h):
  for col in range(w):
   i=row*stride+col*n
   if x[i:i+3]!=y[i:i+3]:changed+=1
   blue,green,red=y[i:i+3]
   if kind=='walls' and green>180 and blue>180 and red<75:colored+=1
   if kind=='ceilings' and red>180 and green<75 and blue<75:colored+=1
 return {'changed_pixels':changed,'probe_color_pixels':colored,'total_pixels':w*h,'changed_fraction':round(changed/(w*h),6),'visible':changed>=250 and colored>=100}

def main():
 ap=argparse.ArgumentParser();ap.add_argument('--exe',type=Path,required=True);ap.add_argument('--reports',type=Path,required=True);ap.add_argument('--room',type=int,default=27);ap.add_argument('--seed',type=int,default=18484);a=ap.parse_args()
 exe=a.exe.resolve();folder=a.reports.resolve();folder.mkdir(parents=True,exist_ok=True)
 report={'version':'2.59.175','executable_sha256':hashlib.sha256(exe.read_bytes()).hexdigest(),'status':'FAILED','captures':{}}
 for kind in ('control','walls','ceilings'):
  name='geometry_visibility_'+kind+'.bmp';target=folder/name
  if target.exists():target.unlink()
  env=os.environ.copy();env.pop('RETRO_FPS_VISUAL_PROBE',None);env.pop('RETRO_FPS_GEOMETRY_PROBE',None)
  if kind!='control':env['RETRO_FPS_GEOMETRY_PROBE']=kind
  cmd=[str(exe),'--seed',str(a.seed),'--capture',str(target),'--capture-cathedral-room',str(a.room),'--capture-yaw-deg','0']
  try:
   run=subprocess.run(cmd,cwd=exe.parent,env=env,capture_output=True,text=True,timeout=45)
   report['captures'][kind]={'exit_code':run.returncode,'image_exists':target.is_file(),'stderr_tail':run.stderr[-1200:],'probe_active':('GEOMETRY_PROBE_ACTIVE: mode='+kind in run.stderr) if kind!='control' else None,'draw_evidence':('GEOMETRY_PROBE_DRAW: mode='+kind in run.stderr) if kind!='control' else None}
   if run.returncode or not target.is_file():break
   if kind!='control' and (not report['captures'][kind]['probe_active'] or not report['captures'][kind]['draw_evidence']):break
  except Exception as e:
   report['captures'][kind]={'error':str(e)};break
 else:
  report['walls']=compare(folder/'geometry_visibility_control.bmp',folder/'geometry_visibility_walls.bmp','walls')
  report['ceilings']=compare(folder/'geometry_visibility_control.bmp',folder/'geometry_visibility_ceilings.bmp','ceilings')
  if report['walls']['visible'] and report['ceilings']['visible']:report['status']='PASS'
  elif report['walls']['visible']:report['status']='PARTIAL_CEILING_NOT_VISIBLE'
  else:report['status']='FAILED_WALL_NOT_VISIBLE'
 (folder/'geometry_visibility_report.json').write_text(json.dumps(report,indent=2)+'\n')
 print('GEOMETRY VISIBILITY:',report['status'],report.get('walls'),report.get('ceilings'))
 return 0 if report['status']=='PASS' else 1
if __name__=='__main__':raise SystemExit(main())
