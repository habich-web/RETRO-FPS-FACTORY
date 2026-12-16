from pathlib import Path
import csv
import sys
import tempfile
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
from analyze_architecture_primitives import analyze
source = (ROOT / 'engine/src/sector_demo.cpp').read_text()
command = (ROOT / 'tools/commands/TEST_CATHEDRAL.bat').read_text()
assert 'RETRO_FPS_PRIMITIVE_AUDIT' in source and 'sector_architecture_primitives.csv' in source
assert 'auditedBegin(GL_QUADS)' in source and 'auditedBegin(GL_TRIANGLES)' in source
assert 'RETRO_FPS_PRIMITIVE_AUDIT=1' in command
assert 'cathedral_primitive_candidates_seed18484.json' in command
with tempfile.TemporaryDirectory() as d:
    p = Path(d)/'p.csv'
    with p.open('w', newline='') as f:
        w=csv.writer(f)
        w.writerow(['room','primitive','vertex_count','min_x','max_x','min_y','max_y','min_z','max_z','vertices'])
        w.writerow([9,'quad',4,0,4,0,0,0,4,'0:0:0;4:0:0;4:0:4;0:0:4'])
        w.writerow([9,'triangle',3,0,1,0,1,0,1,'0:0:0;1:0:0;0:1:1'])
    result=analyze(p)
    assert result['primitive_counts']=={'quad':1,'triangle':1}
    assert result['large_primitive_candidate_count']==1
print('PASS: immediate-mode architectural primitive audit and large polygon ranking')
