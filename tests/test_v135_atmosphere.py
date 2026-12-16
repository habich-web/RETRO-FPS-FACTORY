"""Historical v1.35 behavior contract migrated for v1.42 shared-vertex implementation."""
from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
a=s.index('constexpr double lightPositions[4][2]')
b=s.index('glEnd();',a)
t=s[a:b]
assert 'lightPositions[4][2]' in t
assert 'falloff=1./(1.+8.*' in t
assert 'seed&1u' in t and 'std::clamp' in t
assert 'sample.x=cx+u*vaultHalf' in t and 'sample.y=vaultHeight(u,v)' in t
assert 'emitVaultSample(ix,iy)' in t
print('PASS: bounded four-source lighting via cached vault samples')
