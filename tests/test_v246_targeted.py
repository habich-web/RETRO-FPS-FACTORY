from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'wallQuad(p0,p1,bottom0,bottom1,high,high,wall.material,art);' in s
assert s.count('RETRO FPS FACTORY 2.51.0')>=3
print('v2.46.0 targeted checks PASS')
