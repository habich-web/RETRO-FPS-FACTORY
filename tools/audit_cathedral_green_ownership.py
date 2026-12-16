#!/usr/bin/env python3
"""Attribute saturated-green screenshot pixels to depth-tested surface owners.

This report identifies a render pass, NOT a material or the underlying root cause.
Missing paired owner captures remain INCOMPLETE, never silently inferred.
"""
import argparse,json
from pathlib import Path
from cathedral_visual_evidence import read_bmp
from audit_cathedral_surface_owner import PALETTE

OWNER_BY_RGB={rgb:name for name,rgb in PALETTE.items()}

def is_green(b,g,r):
    # Saturated green diagnostic; deliberately distinct from neutral Gothic stone.
    return g>=65 and g>=r*1.35 and g>=b*1.18 and g-r>=25

def classify(normal,owner):
    w,h,normal_rows=read_bmp(normal)
    ow,oh,owner_rows=read_bmp(owner)
    if (w,h)!=(ow,oh):raise ValueError('Owner and normal captures have different dimensions')
    counts={name:0 for name in PALETTE}
    bounds=[w,h,-1,-1];total=0;upper=0
    owner_bounds={name:[w,h,-1,-1] for name in PALETTE}
    owner_upper={name:0 for name in PALETTE}
    green_points_by_owner={name:set() for name in PALETTE}
    for y,(nr,orr) in enumerate(zip(normal_rows,owner_rows)):
        for x in range(w):
            j=x*3;b,g,r=nr[j:j+3]
            if not is_green(b,g,r):continue
            rgb=tuple(reversed(orr[j:j+3]))
            if rgb not in OWNER_BY_RGB:raise ValueError(f'Unknown stencil color {rgb} at {x},{y}')
            name=OWNER_BY_RGB[rgb]
            counts[name]+=1;total+=1;upper+=int(y<h//2)
            green_points_by_owner[name].add((x,y))
            owner_upper[name]+=int(y<h//2)
            ob=owner_bounds[name]
            owner_bounds[name]=[min(ob[0],x),min(ob[1],y),max(ob[2],x),max(ob[3],y)]
            bounds=[min(bounds[0],x),min(bounds[1],y),max(bounds[2],x),max(bounds[3],y)]
    # v2.372: separate disconnected patches rather than reporting a
    # misleading single bounding box spanning multiple unrelated defects.
    owner_components={}
    for name,points in green_points_by_owner.items():
        if not points:continue
        unseen=set(points);components=[]
        while unseen:
            seed=unseen.pop();stack=[seed];region=[seed]
            while stack:
                x,y=stack.pop()
                for q in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)):
                    if q in unseen:
                        unseen.remove(q);stack.append(q);region.append(q)
            components.append({'pixels':len(region),
                'bounds':[min(x for x,y in region),min(y for x,y in region),
                          max(x for x,y in region),max(y for x,y in region)]})
        owner_components[name]=sorted(components,key=lambda c:-c['pixels'])[:12]
    return {'width':w,'height':h,'green_pixels':total,'green_fraction':round(total/(w*h),7),
            'upper_half_green_pixels':upper,'owner_counts':counts,
            'owner_regions':{name:{'pixels':count,'fraction_of_green':round(count/total,5) if total else 0,
              'bounds':owner_bounds[name],'upper_half_pixels':owner_upper[name]}
              for name,count in counts.items() if count},
            'green_bounds':bounds if total else None,
            'owner_components':owner_components,
            'interpretation':'Stencil identifies the last depth-passing render pass, not the material or root cause.'}

def run(reports):
    manifest=json.loads((reports/'cathedral_multiview_manifest.json').read_text())
    result={'status':'INCOMPLETE','visual_approval':'NOT_VERIFIED','views':[],
            'missing_pairs':[],'green_rule':'g>=65; g>=1.35*r; g>=1.18*b; g-r>=25'}
    for entry in manifest.get('surface_owner_probes',[]):
        normal=reports/entry.get('source_image','')
        owner=reports/entry.get('image','')
        if not entry.get('ok') or not normal.is_file() or not owner.is_file():
            result['missing_pairs'].append(entry.get('source_image','unknown'));continue
        result['views'].append({'normal':normal.name,'owner':owner.name,**classify(normal,owner)})
    expected=len(manifest.get('surface_owner_probes',[]))
    result['expected_pairs']=expected
    if expected>0 and len(result['views'])==expected and not result['missing_pairs']:
        result['status']='MEASURED'
    # Highlight the owner of each affected junction without claiming the
    # underlying material or root cause. Zero-green views have no culprit.
    result['affected_views']=[{'normal':v['normal'],'green_pixels':v['green_pixels'],
        'dominant_owner':max(v['owner_counts'],key=v['owner_counts'].get),
        'dominant_owner_pixels':max(v['owner_counts'].values())}
        for v in result['views'] if v['green_pixels']]
    result['next_action']='Inspect dominant depth-passing render pass at each affected camera; verify with depth-occupancy and normal capture before changing geometry.'
    (reports/'cathedral_green_owner_attribution.json').write_text(json.dumps(result,indent=2)+'\n')
    return 0 if result['status']=='MEASURED' else 2

if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('--reports',type=Path,required=True)
    raise SystemExit(run(parser.parse_args().reports))
