#!/usr/bin/env python3
"""Deterministic Windows frame evidence collection; never asserts visual approval.
Produces an audit trail even when runtime capture is unavailable.
"""
import argparse, json, os, struct, subprocess, hashlib, sys, time
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
SEEDS=(18484,24001,65123,98317,125829)

def bmp_metrics(path):
    """Compute pixel-level indicators, not a semantic defect verdict."""
    data=Path(path).read_bytes()
    if len(data)<54 or data[:2]!=b'BM': raise ValueError('invalid BMP header')
    offset=struct.unpack_from('<I',data,10)[0]
    dib=struct.unpack_from('<I',data,14)[0]
    if dib<40: raise ValueError('unsupported DIB header')
    width,height,planes,bpp=struct.unpack_from('<iiHH',data,18)
    compression=struct.unpack_from('<I',data,30)[0]
    if not (0<width<=8192 and 0<abs(height)<=8192 and planes==1 and bpp in (24,32) and compression==0):
        raise ValueError('unsupported BMP format')
    stride=((width*(bpp//8)+3)//4)*4
    if offset+stride*abs(height)>len(data): raise ValueError('truncated BMP')
    # Sample a deterministic 1/4-resolution grid; group near-neutral, pale pixels.
    step=4; total=0; pale=0; runs=0; maxrun=0
    for y in range(0,abs(height),step):
        run=0; row=offset+y*stride
        for x in range(0,width,step):
            i=row+x*(bpp//8); b,g,r=data[i:i+3]; total+=1
            is_pale=(min(r,g,b)>=92 and max(r,g,b)-min(r,g,b)<=34)
            pale+=is_pale
            if is_pale: run+=1;maxrun=max(maxrun,run)
            elif run: runs+=1;run=0
        if run:runs+=1
    return {'width':width,'height':abs(height),'sha256':hashlib.sha256(data).hexdigest(),
            'sampled_pixels':total,'pale_neutral_fraction':round(pale/max(1,total),5),
            'longest_pale_horizontal_run_samples':maxrun,
            'interpretation':'Non-semantic image statistics; a pale wall may be intentional.'}

def collect(exe, seeds=SEEDS, out=None):
    out=Path(out or ROOT/'reports'/'architecture_capture_evidence.json');out.parent.mkdir(parents=True,exist_ok=True)
    entries=[]
    for seed in seeds:
        frame=out.parent/f'architecture_seed_{seed}.bmp'
        # Never treat a leftover capture from a previous build as new evidence.
        if frame.exists():frame.unlink()
        entry={'seed':seed,'capture':str(frame),'status':'BLOCKED'}
        if not exe.is_file():entry['reason']='Windows executable not available'
        else:
            try:
                p=subprocess.run([str(exe),'--seed',str(seed),'--capture',str(frame)],cwd=exe.parent,
                                 capture_output=True,text=True,timeout=90)
                if p.returncode==0 and frame.is_file():
                    entry.update(status='CAPTURED',metrics=bmp_metrics(frame))
                else:entry['reason']=f'capture exit={p.returncode}; '+(p.stderr+p.stdout)[-300:]
            except (OSError,ValueError,subprocess.TimeoutExpired) as e:entry['reason']=str(e)
        entries.append(entry)
    fractions=[x['metrics']['pale_neutral_fraction'] for x in entries if x['status']=='CAPTURED']
    report={'pixel_indicator_summary':{'minimum':min(fractions) if fractions else None,'maximum':max(fractions) if fractions else None,
            'variation':round(max(fractions)-min(fractions),5) if fractions else None},
            'release':(ROOT/'VERSION').read_text().strip(),'timestamp_utc':time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime()),
            'entries':entries,'captured':sum(x['status']=='CAPTURED' for x in entries),
            'visual_approval':'BLOCKED',
            'note':'Seeded first frames are not matched camera views of reported defects. Pixel statistics cannot certify slab/roof clearance.'}
    out.write_text(json.dumps(report,indent=2)+'\n')
    return report

if __name__=='__main__':
    ap=argparse.ArgumentParser();ap.add_argument('--exe',default=str(ROOT/'dist/RetroFPS/retro_fps_sector_demo.exe'))
    ap.add_argument('--output');args=ap.parse_args()
    report=collect(Path(args.exe),out=args.output)
    print('ARCHITECTURE CAPTURE EVIDENCE:',report['captured'],'/',len(report['entries']),'frames; visual approval BLOCKED')
    sys.exit(0 if report['captured']==len(report['entries']) else 2)
