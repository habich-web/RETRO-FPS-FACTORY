from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert s.count('RETRO FPS FACTORY 2.51.0')>=3
assert 'RETRO FPS FACTORY 2.42.0' not in s
assert 'const double z0=std::max(vaultBoundaryElevation(r,p0),vaultBoundaryElevation(other,p0));' in s
assert 'const double z1=std::max(vaultBoundaryElevation(r,p1),vaultBoundaryElevation(other,p1));' in s
print('v2.42 identity and seam checks passed')
