#!/usr/bin/env python3
"""Summarize stencil owner colors from actual sector_demo capture pixels."""
import argparse,json
from pathlib import Path
from cathedral_visual_evidence import read_bmp
PALETTE={'uncovered':(0,0,0),'floor':(45,210,70),'ceiling':(25,220,245),'wall':(245,55,45),'decoration':(255,210,20),'vault':(225,40,240),'unscoped':(50,90,235),'actor_sprite':(255,140,35),'door_leaf':(160,120,80)}
def measure(path):
    w,h,rows=read_bmp(path)
    counts={k:0 for k in PALETTE};upper={k:0 for k in PALETTE}
    lookup={v:k for k,v in PALETTE.items()}
    for y,row in enumerate(rows):
        for x in range(w):
            b,g,r=row[x*3:x*3+3]
            key=lookup.get((r,g,b))
            if key is None:raise ValueError(f'Unexpected owner color {(r,g,b)} at {x},{y}')
            counts[key]+=1
            if y<h//2:upper[key]+=1
    return {'pixels':counts,'upper_half_pixels':upper,'upper_half_fractions':{k:round(v/(w*(h//2)),6) for k,v in upper.items()}}
def run(reports):
    manifest=json.loads((reports/'cathedral_multiview_manifest.json').read_text())
    result={'status':'INCOMPLETE','visual_approval':'NOT_VERIFIED','legend':PALETTE,'views':[]}
    for entry in manifest.get('surface_owner_probes',[]):
        if not entry.get('ok'):continue
        result['views'].append({'image':entry['image'],'normal':entry['source_image'],**measure(reports/entry['image'])})
    if len(result['views'])==4:result['status']='MEASURED'
    (reports/'cathedral_surface_owner_audit.json').write_text(json.dumps(result,indent=2)+'\n')
    return 0 if result['status']=='MEASURED' else 2
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--reports',type=Path,required=True)
    raise SystemExit(run(p.parse_args().reports))
