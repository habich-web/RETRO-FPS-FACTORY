from pathlib import Path
r=Path(__file__).resolve().parents[1]
s=(r/'engine/src/sector_demo.cpp').read_text()
c=(r/'tools/capture_cathedral_views.py').read_text()
assert 'RETRO_FPS_ROOF_RAY_PROBE' in s
assert 'ROOF_RAY_SAMPLE:' in s and 'ROOF_RAY_SUMMARY:' in s
assert 'glReadPixels(0,0,cw,ch,GL_DEPTH_COMPONENT,GL_FLOAT,rayDepth.data())' in s
assert 'sector::locate(game.world,{hitX,hitY})' in s
assert "len(samples)==72" in c and "result['roof_ray_status']" in c
print('PASS roof-ray depth ownership capture contract')

p=(r/'tools/package_cathedral_reports.py').read_text()
assert "views.get('roof_ray_probes',[])" in p
