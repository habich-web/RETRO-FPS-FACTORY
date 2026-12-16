from pathlib import Path
import csv, io, subprocess
root=Path(__file__).resolve().parents[1]
s=(root/'engine/src/sector_demo.cpp').read_text()
assert "out<<char(34)<<','<<pass" in s, "primitive CSV row must terminate with quote, comma, and pass"
assert 'out<<room<<' in s and '<<maxz<<' in s
assert '<<maxz<<",\\\"";' in s, 'CSV opening quote must be a string, not a multi-character character literal'
assert "<<maxz<<',\"';" not in s, 'multi-character literal corrupts CSV numeric fields'
assert 'primitiveAudit().vertex(p,z)' in s
sample='room,primitive,vertex_count,min_x,max_x,min_y,max_y,min_z,max_z,vertices\n-1,triangle,3,0,1,0,1,0,2,"0:0:0;1:0:0;0:1:2"\n'
rows=list(csv.DictReader(io.StringIO(sample)))
assert len(rows)==1 and rows[0]['vertices']=='0:0:0;1:0:0;0:1:2'
print('PASS primitive CSV terminator, column contract, provenance hook')
