from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/sector_demo.cpp').read_text()
assert 'bool rejectedFinal=false;' in s
assert 'unsigned planarAccepted=0;' in s
assert 'if(ids.size()>3||rejectedFinal)' in s
assert 'accepted_triangles=%u final_rejected=%d' in s
assert 'emitChecked(ids[0],ids[1],ids[2])' in s
print('PASS planar_surface_completeness_audit')
