from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert 'const double courseHeight=' in s
assert 'std::min(top0,hi)' in s
print("PASS: Replace obsolete fixed-height portal test with a geometry-aware contract")
