#!/usr/bin/env python3
"""Deterministic screenshot-space diagnostics; metrics are not visual approval."""
import argparse, json
from pathlib import Path
from cathedral_visual_evidence import read_bmp

def measure(path):
    w,h,rows=read_bmp(path)
    # Upper image band is a repeatable proxy for overhead visibility, not geometry identity.
    top=rows[:max(1,h//3)]
    dark=pale=total=0
    for row in top[::4]:
        for x in range(0,w,4):
            b,g,r=row[x*3:x*3+3]
            lum=(int(r)*3+int(g)*6+int(b))//10
            dark+=lum<32
            pale+=lum>195 and max(r,g,b)-min(r,g,b)<28
            total+=1
    return {'image':path.name,'width':w,'height':h,'upper_band_dark_fraction':round(dark/total,5),
            'upper_band_pale_fraction':round(pale/total,5),'interpretation':'SCREEN_SPACE_HEURISTIC_ONLY'}

def run(reports):
    names=[f'cathedral_vault_seed18484_room{room}_yaw{yaw}_pitch38.bmp' for room in (27,39) for yaw in (0,180)]
    result={'status':'INCOMPLETE','visual_approval':'NOT_VERIFIED','note':'Dark pixels may be intended shadows; pale pixels may be valid highlights. Compare actual screenshots before fixing geometry.','views':[],'errors':[]}
    for name in names:
        try:result['views'].append(measure(reports/name))
        except (OSError,ValueError) as e:result['errors'].append(f'{name}: {e}')
    if len(result['views'])==4:result['status']='MEASURED'
    (reports/'cathedral_screen_space_audit.json').write_text(json.dumps(result,indent=2)+'\n')
    return 0 if not result['errors'] else 2

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--reports',type=Path,default=Path('reports'))
    raise SystemExit(run(p.parse_args().reports))
