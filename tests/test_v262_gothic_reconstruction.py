from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const int finish=landmark?6:wall.material;' in s
assert 'const int slices=vaulted?64:1;' in s
assert 'constexpr int edgeSegments=64;' in s
assert 'std::min(.45f,cathedral::lightFalloff(dx,dy,dz))' in s
assert 'strength*light.green*.52f' in s
assert 'const bool gothicDoor=' in s
assert 'roomVaultPortalTransitions' in s
print('PASS: material, lighting, seam resolution and preservation source checks')
