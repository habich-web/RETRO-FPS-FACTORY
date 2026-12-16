from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'if(r.walls.size()<4)return false;' in s
assert 'boxArea*1e-5' in s
assert 'if(!(horizontal||vertical))return false;' in s
assert 'const double ex=sx*.5,ey=sy*.5;' in s if '2.26.0' in s or any(f'2.{n}.0' in s for n in range(27,30)) else True
assert 'v1.07: bridge the perimeter gap' not in s if any(f'2.{n}.0' in s for n in range(27,30)) else True
assert 'SDLK_F8' in s and 'SDLK_F9' in s
print('Ceiling source regression checks passed')
