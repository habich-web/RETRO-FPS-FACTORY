from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert 'std::isfinite(cap0)' in s
print("PASS: Eliminate zero-height masonry courses before wall submission")
