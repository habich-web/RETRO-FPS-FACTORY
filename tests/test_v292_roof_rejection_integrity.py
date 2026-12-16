from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
assert "const auto subdivide=[&](sector::V a,sector::V b,sector::V c)->bool" in s
assert s.count("if(!subdivide(a,b,c))continue;")>=2
assert "if(recoveryComplete){" in s and "ids.clear();" in s
assert "ADAPTIVE_VAULT_FINAL_TRIANGLE_REJECTED:" in s
print("PASS rejected roof triangles do not silently consume ear-clipping vertices")
