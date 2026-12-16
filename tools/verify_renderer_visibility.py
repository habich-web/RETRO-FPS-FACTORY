#!/usr/bin/env python3
"""Capture an A/B pair from the same executable and camera; fail on invisible probe."""
import argparse,hashlib,json,os,struct,subprocess
from pathlib import Path

def bmp_pixels(path):
    b=path.read_bytes()
    if len(b)<54 or b[:2]!=b'BM':raise ValueError('invalid BMP '+str(path))
    offset=struct.unpack_from('<I',b,10)[0]
    w,h=struct.unpack_from('<ii',b,18)
    bits=struct.unpack_from('<H',b,28)[0]
    if w<=0 or h==0 or bits not in (24,32):raise ValueError('unsupported BMP')
    stride=((w*(bits//8)+3)//4)*4
    if len(b)<offset+stride*abs(h):raise ValueError('truncated BMP')
    return w,abs(h),bits,b[offset:offset+stride*abs(h)],stride

def compare(a,b):
    w,h,bits,x,s=bmp_pixels(a)
    wb,hb,bb,y,sy=bmp_pixels(b)
    if (w,h,bits,s)!=(wb,hb,bb,sy):raise ValueError('dimensions or pixel format differ')
    pixel_bytes=bits//8
    changed=0; magenta=0; total=w*h
    for row in range(h):
        for col in range(w):
            i=row*s+col*pixel_bytes
            a_rgb=x[i:i+3];b_rgb=y[i:i+3]
            if a_rgb!=b_rgb:changed+=1
            if b_rgb[0]>225 and b_rgb[1]<35 and b_rgb[2]>225:magenta+=1
    return {'width':w,'height':h,'changed_pixels':changed,'changed_fraction':round(changed/total,6),'magenta_pixels_in_probe':magenta,'passed':changed>=8000 and magenta>=8000}

def main():
    ap=argparse.ArgumentParser();ap.add_argument('--exe',type=Path,required=True);ap.add_argument('--reports',type=Path,required=True);ap.add_argument('--seed',type=int,default=18484);ap.add_argument('--room',type=int,default=27);a=ap.parse_args()
    a.reports.mkdir(parents=True,exist_ok=True)
    exe=a.exe.resolve();reports=a.reports.resolve()
    report={'version':'2.59.170','executable_sha256':hashlib.sha256(exe.read_bytes()).hexdigest(),'status':'FAILED'}
    for probe,name in [(False,'renderer_visibility_control.bmp'),(True,'renderer_visibility_probe.bmp')]:
        target=reports/name
        if target.exists():target.unlink()
        env=os.environ.copy();env.pop('RETRO_FPS_VISUAL_PROBE',None)
        if probe:env['RETRO_FPS_VISUAL_PROBE']='1'
        cmd=[str(exe),'--seed',str(a.seed),'--capture',str(target),'--capture-cathedral-room',str(a.room),'--capture-yaw-deg','0']
        run=subprocess.run(cmd,cwd=exe.parent,env=env,capture_output=True,text=True,timeout=45)
        report[name]={'exit_code':run.returncode,'exists':target.is_file(),'probe_logged':'VISUAL_PROBE_V259170' in run.stderr,'stderr_tail':run.stderr[-450:]}
        if run.returncode or not target.is_file():break
    else:
        report['comparison']=compare(reports/'renderer_visibility_control.bmp',reports/'renderer_visibility_probe.bmp')
        if report['comparison']['passed'] and report['renderer_visibility_probe.bmp']['probe_logged']:report['status']='PASS'
    (reports/'renderer_visibility_report.json').write_text(json.dumps(report,indent=2)+'\n')
    print('RENDERER VISIBILITY:',report['status'],report.get('comparison',''))
    return 0 if report['status']=='PASS' else 1
if __name__=='__main__':raise SystemExit(main())
