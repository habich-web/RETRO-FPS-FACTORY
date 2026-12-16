#!/usr/bin/env python3
"""Compare normal/clear-color-probe captures at identical camera poses.

Magenta pixels that appear ONLY in the probe are uncovered framebuffer pixels.
This does not establish why geometry is absent (sky, portal, or renderer bug).
"""
import argparse,json
from pathlib import Path
from cathedral_visual_evidence import read_bmp

def analyze(normal:Path,probe:Path):
    w,h,rows=read_bmp(normal)
    wp,hp,prows=read_bmp(probe)
    if (w,h)!=(wp,hp):raise ValueError('Capture dimensions differ')
    uncovered=upper=0
    bounds=[w,h,-1,-1]
    for y,(row,prow) in enumerate(zip(rows,prows)):
        for x in range(w):
            b,g,r=prow[x*3:x*3+3]
            # Readback of an 8-bit framebuffer may differ by one unit.
            if r>=250 and b>=250 and g<=5:
                uncovered+=1
                upper+=y<h//2
                bounds=[min(bounds[0],x),min(bounds[1],y),max(bounds[2],x),max(bounds[3],y)]
    return {'width':w,'height':h,'uncovered_fraction':round(uncovered/(w*h),6),
            'uncovered_upper_half_fraction':round(upper/(w*max(1,h//2)),6),
            'uncovered_pixel_bounds':bounds if uncovered else None,
            'interpretation':'CLEAR_COLOR_PIXELS_NOT_CAUSE_OF_MISSING_GEOMETRY'}

def run(reports:Path):
    manifest=json.loads((reports/'cathedral_multiview_manifest.json').read_text())
    result={'status':'INCOMPLETE','visual_approval':'NOT_VERIFIED','views':[],
            'note':'Magenta reveals uncovered framebuffer pixels, which may be intentional outdoor sky. A nonmagenta dark area is covered by rendered geometry or fog; depth/ownership still require investigation.'}
    for item in manifest.get('void_probes',[]):
        if not item.get('ok'):continue
        metrics=analyze(reports/item['source_image'],reports/item['image'])
        result['views'].append({'normal':item['source_image'],'probe':item['image'],**metrics})
    if len(result['views'])==4:result['status']='MEASURED'
    (reports/'cathedral_void_probe_audit.json').write_text(json.dumps(result,indent=2)+'\n')
    return 0 if result['status']=='MEASURED' else 2

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--reports',type=Path,default=Path('reports'))
    raise SystemExit(run(p.parse_args().reports))
