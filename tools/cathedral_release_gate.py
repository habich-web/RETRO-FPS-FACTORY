"""Conservative machine-readable visual release gate (never asserts visual correctness)."""
import json,sys
from pathlib import Path
from cathedral_visual_audit import NAMES,audit

def spatial_regression(current, baseline, tolerance=2.0):
    """Compare like-for-like camera grids; never infer surface ownership."""
    a=json.loads(Path(current).read_text(encoding="utf-8"))
    b=json.loads(Path(baseline).read_text(encoding="utf-8"))
    if (a.get("camera"),a.get("image_dimensions"),a.get("grid_dimensions")) != (b.get("camera"),b.get("image_dimensions"),b.get("grid_dimensions")):
        return {"status":"INCOMPARABLE","reason":"Camera or image/grid dimensions differ"}
    old={(r["column"],r["row"]):r["green_percent"] for r in b["regions"]}
    new={(r["column"],r["row"]):r["green_percent"] for r in a["regions"]}
    if old.keys()!=new.keys():
        return {"status":"INCOMPARABLE","reason":"Spatial cells differ"}
    increases=[{"column":x,"row":y,"increase_percentage_points":round(v-old[x,y],2)} for (x,y),v in new.items() if v-old[x,y]>tolerance]
    return {"status":"REGRESSION" if increases else "NO_LARGE_GREEN_REGRESSION","tolerance_percentage_points":tolerance,"increased_cells":sorted(increases,key=lambda r:-r["increase_percentage_points"]),"note":"Color classification is not proof of geometric ownership or visual correctness"}


def evaluate(folder,baseline=None):
    folder=Path(folder);baseline=Path(baseline) if baseline else None
    rows=[];warnings=[]
    for name in NAMES:
        current=folder/name
        if not current.exists():
            warnings.append('Missing view: '+name);continue
        old=baseline/name if baseline else None
        r=audit(current,old)
        rows.append(r)
    if len(rows)!=len(NAMES):warnings.append(f'Only {len(rows)}/{len(NAMES)} standard views present')
    if baseline:
        compared=[r for r in rows if 'changed_percent' in r]
        if len(compared)!=len(rows):warnings.append('Baseline incomplete; no full visual comparison')
        if compared and all(r['changed_percent']<0.1 for r in compared):
            warnings.append('All views changed <0.1%; possible visually inert update')
    spatial=None
    spatial_name='cathedral_spatial_diagnostics.json'
    if baseline:
        if (folder/spatial_name).exists() and (baseline/spatial_name).exists():
            spatial=spatial_regression(folder/spatial_name,baseline/spatial_name)
            if spatial['status']=='REGRESSION':warnings.append('Spatial green regression in '+str(len(spatial['increased_cells']))+' cells')
            elif spatial['status']=='INCOMPARABLE':warnings.append('Spatial diagnostics incomparable')
        else:warnings.append('Spatial diagnostics absent from current or baseline; regional regression unverified')
    summary={'spatial_regression':spatial,'views_captured' :len(rows),'views_expected':len(NAMES),
             'mean_green_percent':round(sum(r['green_percent'] for r in rows)/len(rows),3) if rows else None,
             'worst_green_view':max(rows,key=lambda r:r['green_percent'])['image'] if rows else None,
             'warnings':warnings,'visual_quality_verified':False,
             'reason':'Image color/coverage metrics cannot establish correct architecture or absence of gaps.'}
    (folder/'cathedral_release_gate.json').write_text(json.dumps(summary,indent=2)+'\n')
    return summary
if __name__=='__main__':
    print('VISUAL RELEASE GATE:',evaluate(*sys.argv[1:]))
