from pathlib import Path
source=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "- .14" not in source
assert "-.14;" in source
assert "1.05/(1.+.75*" in source
