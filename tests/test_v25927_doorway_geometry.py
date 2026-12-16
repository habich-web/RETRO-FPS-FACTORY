import csv,sys,tempfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'tools'))
from check_doorway_primitives import scan
src=(root/'engine/src/sector_demo.cpp').read_text()
assert 'const double sharedCeiling=std::min(r.ceil,neighbor.ceil);' in src
assert 'const double sharedCeiling=std::min(r.ceil,n.ceil);' in src
assert 'roomHasVaultCanopy(room)||roomUsesAdaptiveVault(room)' in src
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'p.csv';a=Path(d)/'a.csv'
 with a.open('w',newline='') as f:
  w=csv.writer(f);w.writerow(['room','wall','other_room','ax','ay','bx','by','floor','top']);w.writerow([2,1,3,0,0,4,0,0,2.4])
 with p.open('w',newline='') as f:
  w=csv.writer(f);w.writerow(['room','primitive','vertices','render_pass']);w.writerow([2,'quad','0:0:0;4:0:0;4:0:3;0:0:3','wall_or_portal']);w.writerow([3,'quad','0:0:0;4:0:0;4:0:3;0:0:3','wall_or_portal'])
 result=scan(p,a);assert result['coplanar_doorway_overlap_candidates']==1,result
print('PASS shared portal ceiling bounds and doorway overlap audit')
