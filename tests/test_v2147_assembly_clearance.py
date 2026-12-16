from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'constexpr double assemblyWallInset=1.80;' in s
assert 'wallMid+inward*assemblyWallInset' in s
assert 'constexpr double centerCorridorRadius=1.10;' in s
assert 'center_rejected=%u' in s
assert 'no_anchor=%u' in s
assert 'room 27 had 267 solid/portal basalt' in s
print('PASS v2.147 wall inset and rejection diagnostics')
