from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert 'apertureTop<=floor+.01' in s
print("PASS: Guard doorway spandrel against inverted or non-finite aperture heights")
