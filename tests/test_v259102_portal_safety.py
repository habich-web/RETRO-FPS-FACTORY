from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert 'frameWidth=std::min(span*.24' in s
print("PASS: Bound portal frame thickness by actual aperture width")
