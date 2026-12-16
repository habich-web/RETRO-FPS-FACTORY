"""Verify scoped primitive provenance and analyzer handling of the new CSV field."""
import csv
import sys
import tempfile
from pathlib import Path

root = Path(__file__).resolve().parents[1]
src = (root / 'engine/src/sector_demo.cpp').read_text(encoding='utf-8')
assert 'ArchitectureTraceScope roomTrace(static_cast<int>(i))' in src
assert 'PrimitivePassScope pass("architectural_decoration")' in src
assert 'PrimitivePassScope pass("wall_or_portal")' in src
assert 'PrimitivePassScope pass("floor")' in src
assert 'PrimitivePassScope pass("ceiling")' in src
assert 'out<<char(34)<<\',\'<<pass' in src
sys.path.insert(0, str(root / 'tools'))
from analyze_architecture_primitives import analyze
with tempfile.TemporaryDirectory() as d:
    p = Path(d) / 'primitives.csv'
    with p.open('w', newline='') as f:
        w = csv.writer(f)
        w.writerow(['room','primitive','vertex_count','min_x','max_x','min_y','max_y','min_z','max_z','vertices','render_pass'])
        w.writerow([22,'quad',4,0,8,0,0,0,6,'0:0:0;8:0:0;8:0:6;0:0:6','wall_or_portal'])
    result = analyze(p)
    assert result['invalid_rows'] == 0, result
    assert result['unattributed_primitive_count'] == 0, result
    assert result['render_pass_counts']['wall_or_portal'] == 1
    assert result['large_primitive_candidates'][0]['room'] == '22'
print('PASS scoped primitive provenance and CSV analyzer')
