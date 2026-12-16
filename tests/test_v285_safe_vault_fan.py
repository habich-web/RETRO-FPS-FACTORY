from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "v2.285: A consistent turning direction alone is insufficient" in s
assert "if(j==i+1 || (i==0 && j+1==ids.size()))continue;" in s
assert "abC*abD<0.0 && cdA*cdB<0.0" in s
assert s.index("abC*abD<0.0")<s.index("if(convexRemainder){\n    const auto anchor")
print("PASS v285_safe_vault_fan")
