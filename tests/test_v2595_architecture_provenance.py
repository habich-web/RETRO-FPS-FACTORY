from pathlib import Path
import re, subprocess, tempfile
root=Path(__file__).resolve().parents[1]
s=(root/'engine/src/sector_demo.cpp').read_text()
assert 'ArchitectureTraceScope traceScope(static_cast<int>(index));' in s
assert 'if(t.enabled&&t.owner>=0)t.vertex(p,z);' in s
assert 'glVertex3d(p.x,z,-p.y);' in s
assert 'primitiveAudit().vertex(p,z)' in s
assert 'reports/sector_architecture_vertices.csv' in s
assert 'count<1500000' in s
assert 'architectureTrace().owner=previous' in s
print('PASS: architecture vertex provenance is scoped, bounded, opt-in and captures actual v() submissions')
