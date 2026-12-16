from pathlib import Path
source=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "float(cyan*.015+amber*.010)" in source
assert "float(amber*.020)" in source
