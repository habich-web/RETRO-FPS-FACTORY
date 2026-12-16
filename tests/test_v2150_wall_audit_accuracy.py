from pathlib import Path
import csv,subprocess,sys,tempfile
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'stone?"world_tangent":"local"' in s
assert 'const sector::V tangent=width>1e-9?' in s
assert 'const bool alongX=std::abs(b.x-a.x)' not in s
assert 'const sector::V masonryTangent=wallLength>1e-9?' in s
with tempfile.TemporaryDirectory() as d:
    f=Path(d)/'audit.csv'
    with f.open('w',newline='') as h:
        w=csv.DictWriter(h,fieldnames=['room','role','effective_texture','gothic_context','material','width','max_height','uv_axis','uv_start','uv_end']);w.writeheader()
        w.writerow(dict(room=27,role='sector_wall_or_portal',effective_texture='basalt',gothic_context=1,material=7,width=10,max_height=6,uv_axis='world_tangent',uv_start=3.2,uv_end=6.4))
    r=subprocess.run([sys.executable,str(Path(__file__).resolve().parents[1]/'tools/analyze_cathedral_wall_audit.py'),str(f)],capture_output=True,text=True)
    assert r.returncode==0,(r.stdout,r.stderr)
    assert 'Warnings: 0' in r.stdout
print('PASS v2.150 wall audit matches canonical UV mapping and analyzer works')
