"""Summarize actual wall submissions from an opt-in Windows renderer capture."""
import csv, json, math, sys
from collections import Counter
from pathlib import Path

def summarize(source):
    counts=Counter(); suspicious=[]; total=0; invalid=0
    with Path(source).open(newline='', encoding='utf-8') as handle:
        for row in csv.DictReader(handle):
            total+=1
            try:
                width=float(row['width']); height=float(row['max_height'])
                coords=[float(row[k]) for k in ('ax','ay','bx','by','low_a','low_b','high_a','high_b')]
                if not all(math.isfinite(v) for v in coords+[width,height]) or width<=0 or height<=0:
                    invalid+=1; continue
                role=row['role']; counts[role]+=1
                if width>=0.8 and height>=3:
                    suspicious.append({'room':row['room'],'wall':row['wall'],'role':role,'material':row['material'],'width':round(width,3),'height':round(height,3),'area_proxy':round(width*height,3)})
            except (ValueError, KeyError):
                invalid+=1
    suspicious.sort(key=lambda x:x['area_proxy'],reverse=True)
    return {'wall_submissions':total,'invalid_rows':invalid,'roles':dict(counts),'large_wall_candidates':suspicious[:40], 'note':'Large faces are investigation candidates, not proof of green pixels. Correlate with the BMP and isolation captures.'}

if __name__=='__main__':
    if len(sys.argv)!=3: sys.exit('usage: cathedral_wall_audit_summary.py input.csv output.json')
    result=summarize(sys.argv[1]); Path(sys.argv[2]).write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
    print('Wall audit:',result['wall_submissions'],'submissions;',result['invalid_rows'],'invalid')
