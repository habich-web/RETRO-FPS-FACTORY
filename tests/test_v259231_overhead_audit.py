"""Vault roofs are overhead geometry even when the flat ceiling pass is empty."""
import csv
import json
import tempfile
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from audit_cathedral_rooms import audit
with tempfile.TemporaryDirectory() as d:
    d=Path(d)
    manifest=d/'manifest.json'
    manifest.write_text(json.dumps({'seed':18484,'status':'OK','captures':[{'room':27,'ok':True},{'room':39,'ok':True},{'room':40,'ok':True}]}))
    csvpath=d/'primitives.csv'
    with csvpath.open('w',newline='') as f:
        w=csv.DictWriter(f,fieldnames=['room','render_pass']);w.writeheader()
        w.writerows([{'room':27,'render_pass':'vault_roof_geometry'},{'room':27,'render_pass':'vault_roof_geometry'},{'room':39,'render_pass':'ceiling'}])
    result=audit(csvpath,manifest)
    a,b,c=result['rooms']
    assert a['overhead_submission']['vault_roof_primitives']==2
    assert a['overhead_submission']['has_recorded_overhead_geometry']
    assert 'NO_RECORDED_OVERHEAD_SURFACE_IN_CAPTURED_ROOM' not in a['flags']
    assert b['overhead_submission']['flat_ceiling_primitives']==1
    assert 'NO_RECORDED_OVERHEAD_SURFACE_IN_CAPTURED_ROOM' in c['flags']
print('Vault roof vs flat ceiling submission classification PASS')
