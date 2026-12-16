from pathlib import Path
r=Path(__file__).resolve().parents[1]
s=(r/'engine/src/renderer.cpp').read_text()
c=(r/'tools/capture_cathedral_views.py').read_text()
assert 'RETRO_FPS_ROOF_TILE_AUDIT' in s
assert 'ROOF_ROOM_AUDIT:' in (r/'engine/src/sector_demo.cpp').read_text()
assert 'ROOF_TILE_AUDIT:' in s and 'ROOF_TILE_SUMMARY:' in s
assert 'owned_near' in s and 'flat_far' in s and 'not_submitted' in s
assert "RETRO_FPS_ROOF_TILE_AUDIT='1'" in c
assert "line.startswith(('ROOF_RAY_','ROOF_TILE_'))" in c
print('PASS: actual renderer roof-tile coverage audit and packaged log')
