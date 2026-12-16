#!/usr/bin/env python3
"""Compare exact-camera normal/F8/F9 architecture captures (Windows only)."""
import argparse,hashlib,json,os,struct,subprocess
from pathlib import Path

def bmp_rgb(path):
 data=path.read_bytes()
 if data[:2]!=b"BM":raise ValueError("invalid BMP")
 off=struct.unpack_from("<I",data,10)[0];w,h=struct.unpack_from("<ii",data,18);bpp=struct.unpack_from("<H",data,28)[0]
 if bpp not in (24,32) or w<=0 or not h:raise ValueError("unsupported BMP")
 stride=((w*bpp+31)//32)*4
 pixels=bytearray()
 for y in range(abs(h)):
  row=data[off+y*stride:off+y*stride+w*(bpp//8)]
  for x in range(0,len(row),bpp//8):pixels.extend(row[x:x+3])
 return w,abs(h),pixels

def run(exe,out,room,yaw,mode):
 env=os.environ.copy();env.pop("RETRO_FPS_CAPTURE_ARCH_MODE",None)
 if mode:env["RETRO_FPS_CAPTURE_ARCH_MODE"]=mode
 cmd=[str(exe),"--seed","18484","--capture",str(out),"--capture-cathedral-room",str(room),"--capture-yaw-deg",str(yaw)]
 p=subprocess.run(cmd,cwd=exe.parent,env=env,capture_output=True,text=True,timeout=45)
 if p.returncode or not out.is_file():raise RuntimeError(f"{mode or 'control'} capture failed: {p.returncode} {p.stderr[-400:]}")
 return {'file':out.name,'sha256':hashlib.sha256(out.read_bytes()).hexdigest()}

def audit(exe,reports,rooms):
 report={'status':'INCOMPLETE','comparison':'SAME_CAMERA_NORMAL_VS_F8_F9','rooms':[],'limits':['Changed pixels do not prove architectural quality','F8 deliberately disables depth for decorations','F9 hides solid wall backing only; portal geometry remains']}
 for room in rooms:
  shots={}
  for label,mode in [('normal',None),('reveal','reveal'),('hide_backing','hide_backing')]:
   target=reports/f'architecture_visibility_room{room}_{label}.bmp'
   target.unlink(missing_ok=True)
   shots[label]=run(exe,target,room,0,mode)
  a=bmp_rgb(reports/shots['normal']['file']); changes={}
  for label in ('reveal','hide_backing'):
   b=bmp_rgb(reports/shots[label]['file'])
   if a[:2]!=b[:2]:raise ValueError('capture dimensions differ')
   total=len(a[2])//3
   changed=sum(a[2][i:i+3]!=b[2][i:i+3] for i in range(0,len(a[2]),3))
   changes[label]={'changed_pixels':changed,'changed_fraction':round(changed/total,6),'classification':'VISIBLE_CHANGE' if changed else 'NO_VISIBLE_CHANGE'}
  report['rooms'].append({'room':room,'yaw':0,'captures':shots,'comparisons':changes})
 report['status']='CAPTURED';return report

def main():
 a=argparse.ArgumentParser();a.add_argument('--exe',type=Path,required=True);a.add_argument('--reports',type=Path,required=True);a.add_argument('--manifest',type=Path,required=True);args=a.parse_args()
 rooms=json.loads(args.manifest.read_text())['rooms'];result=audit(args.exe.resolve(),args.reports.resolve(),rooms)
 (args.reports/'architecture_occlusion_audit.json').write_text(json.dumps(result,indent=2)+'\n')
 for r in result['rooms']:print('ARCHITECTURE OCCLUSION',r['room'],r['comparisons'])
 return 0
if __name__=='__main__':raise SystemExit(main())
