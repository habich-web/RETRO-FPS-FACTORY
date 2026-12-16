from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const bool gothicCanopy=(r.kind==72 || r.kind==73);' in s
assert 'if(!gothicCanopy){' in s
assert 'glColor3f(.39f,.40f,.41f);' in s
assert 'const double roof0=std::max(vaultBoundaryElevation(r,p0),vaultBoundaryElevation(neighbor,p0));' in s
print('PASS: gothic canopy halo isolation, masonry rib tint, v335 roof patch retained')
