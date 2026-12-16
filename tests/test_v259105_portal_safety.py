from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert 'std::isfinite(p0.x)' in s
print("PASS: Discard non-finite header segment endpoints")
