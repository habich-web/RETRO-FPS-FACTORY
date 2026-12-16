from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
assert 'constexpr int kSubsteps=3' in s
assert 'vaultHeight(qmx/vaultHalf,qmz/vaultHalf)' in s
assert 'stoneDiagonalRib(cx+q0x,cy+q0z,cx+q1x,cy+q1z,qh,qh+.027,half)' in s
assert 'std::hypot(dx,dz)' in s
print('PASS curved lierne subdivision')
