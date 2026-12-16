from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert 'ROOF_RAY_WALL_PATH:' in s
assert 'atZ=eyeHeight+dz*closest' in s
assert 'edge.lintel>0?edge.lintel:1e6' in s
assert 'reason="portal_height_blocked"' in s
assert 'reason="solid_wall"' in s
assert 'previousT=closest' in s
print("PASS v2.59.313 wall-path diagnostic contract")
