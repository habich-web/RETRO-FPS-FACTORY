from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'std::clamp(zm,std::max(r.floor,other.floor),high)' in s
assert s.count('RETRO FPS FACTORY 2.51.0')>=3
print('v2.48.0 targeted checks PASS')
