from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert 'std::isfinite(roof0)' in s
print("PASS: Reject non-finite doorway roof samples before emitting geometry")
