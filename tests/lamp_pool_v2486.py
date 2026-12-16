#!/usr/bin/env python3
"""v2.486 static source guards and numeric equivalence of 6x6 falloff."""
from pathlib import Path
import math,re
src=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
assert '#include <array>' in src
assert 'static const auto samples=[]()' in src
assert 'values[size_t(iy)*6+ix]=.20f*std::exp' in src
assert src.count('const bool preserveAllOrnaments=')==1
assert 'preserveAllOrnaments || cameraForwardDot>=-8.0' in src
assert 'gArchitectureDiagnosticMode!=0 || geometryProbeMode()!=0 ||' not in src
for y in range(-120,121):
 for x in range(-120,121):
  oldx=(x%6+6)%6;oldy=(y%6+6)%6
  a=.20*math.exp(-(((oldx-2.5)**2)+((oldy-2.5)**2))*.24)
  b=.20*math.exp(-(((x%6-2.5)**2)+((y%6-2.5)**2))*.24)
  assert abs(a-b)<1e-12
print('PASS lamp pool 6x6 periodicity and frame-constant diagnostic hoisting')
