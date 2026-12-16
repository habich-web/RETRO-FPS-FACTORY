from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert s.count('RETRO FPS FACTORY 2.51.0')>=3
assert 'const double bottom0=std::clamp(z0,std::max(r.floor,other.floor),high);' in s
assert 'const double bottom1=std::clamp(z1,std::max(r.floor,other.floor),high);' in s
assert 'wallQuad(p0,p1,bottom0,bottom1,high,high,wall.material,art);' in s
assert 'const int segments=32;' in s
assert 'const sector::V pm=a+(b-a)*((t0+t1)*.5);' in s
print('v2.45 vault release source checks PASS')
