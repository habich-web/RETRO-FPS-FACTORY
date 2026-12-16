from pathlib import Path
root=Path(__file__).resolve().parents[1]
s=(root/'engine/src/sector_demo.cpp').read_text()
c=(root/'tools/capture_cathedral_views.py').read_text()
for token in ('struct SubmittedBand','submitted.push_back','ROOF_RAY_SUBMITTED_COVERAGE:', 'ray_band_hits=%d','sector::dot(crossing-band.a,edgeVector)'):
 assert token in s, token
assert "RETRO_FPS_WALL_AUDIT='1'" in c
print('PASS v2.59.315 submitted wall-band correlation contract')
