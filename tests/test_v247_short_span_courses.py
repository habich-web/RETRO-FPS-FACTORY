from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "length<.08" not in s
assert s.count("length<.04") == 3
assert "const unsigned leftRib=curvedVaultRib" in s
print("PASS short-span course validation")
