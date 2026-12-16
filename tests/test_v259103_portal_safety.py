from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert 'lintelBottom=std::max(floor+.01' in s
print("PASS: Prevent portal lintel cap from dipping below the opening")
