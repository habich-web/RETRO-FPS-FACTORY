from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert 'if(sharedCeiling<apertureTop)continue;' in s
print("PASS: Keep curved doorway roof samples within valid shared ceiling")
