#!/usr/bin/env python3
"""Cross-check actual depth occupancy against stencil-owner gaps, per matched pixel.

A black stencil pixel is not automatically missing geometry: depth determines
whether geometry wrote depth. Screenshots are diagnostic, not visual approval.
"""
import argparse,json
from pathlib import Path
from cathedral_visual_evidence import read_bmp

BLACK=(0,0,0)
CLEAR=(255,80,0)
COVERED=(20,220,90)

def classify(normal,owner,depth):
    w,h,nrows=read_bmp(normal)
    ow,oh,orows=read_bmp(owner)
    dw,dh,drows=read_bmp(depth)
    if (w,h)!=(ow,oh) or (w,h)!=(dw,dh):
        raise ValueError('Matched captures must have identical dimensions')
    total=w*h;unclassified=0;empty=0;occupied=0;dark_occupied=0;dark_empty=0
    bounds=[w,h,-1,-1]
    # Ignore HUD and report upper half separately for ceiling investigation.
    upper={'unclassified':0,'unclassified_depth_clear':0,'unclassified_depth_covered':0,
           'dark_unclassified_depth_clear':0,'dark_unclassified_depth_covered':0}
    for y in range(h):
        for x in range(w):
            j=x*3
            owner_rgb=tuple(orows[y][j:j+3][::-1]);depth_rgb=tuple(drows[y][j:j+3][::-1])
            if depth_rgb not in (CLEAR,COVERED):raise ValueError(f'Invalid depth diagnostic color {depth_rgb}')
            if owner_rgb!=BLACK:continue
            unclassified+=1
            is_clear=depth_rgb==CLEAR
            empty+=is_clear;occupied+=not is_clear
            normal_bgr=nrows[y][j:j+3]
            dark=max(normal_bgr)<75
            dark_empty+=int(dark and is_clear);dark_occupied+=int(dark and not is_clear)
            if y<h//2:
                upper['unclassified']+=1
                upper['unclassified_depth_clear']+=is_clear
                upper['unclassified_depth_covered']+=not is_clear
                upper['dark_unclassified_depth_clear']+=int(dark and is_clear)
                upper['dark_unclassified_depth_covered']+=int(dark and not is_clear)
                bounds=[min(bounds[0],x),min(bounds[1],y),max(bounds[2],x),max(bounds[3],y)]
    return {'width':w,'height':h,'unclassified_pixels':unclassified,
            'unclassified_depth_clear':empty,'unclassified_depth_covered':occupied,
            'dark_unclassified_depth_clear':dark_empty,'dark_unclassified_depth_covered':dark_occupied,
            'upper_half':upper,'upper_unclassified_bounds':bounds if upper['unclassified'] else None,
            'unclassified_fraction':round(unclassified/total,6)}

def run(reports):
    manifest=json.loads((reports/'cathedral_multiview_manifest.json').read_text())
    owners={v['source_image']:v for v in manifest.get('surface_owner_probes',[]) if v.get('ok')}
    result={'status':'INCOMPLETE','visual_approval':'NOT_VERIFIED','views':[],
            'interpretation':'Stencil-black plus depth-covered means unclassified depth-writing geometry; stencil-black plus depth-clear means no depth-writing geometry at that pixel. Neither alone proves a roof defect.'}
    for item in manifest.get('depth_occupancy_probes',[]):
        source=item.get('source_image')
        if not item.get('ok') or source not in owners:continue
        o=owners[source]
        result['views'].append({'normal':source,'surface_owner':o['image'],
            'depth_occupancy':item['image'],**classify(reports/source,reports/o['image'],reports/item['image'])})
    if len(result['views'])==4:result['status']='MEASURED'
    (reports/'cathedral_depth_ownership_audit.json').write_text(json.dumps(result,indent=2)+'\n')
    return 0 if result['status']=='MEASURED' else 2
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--reports',type=Path,required=True)
    raise SystemExit(run(p.parse_args().reports))
