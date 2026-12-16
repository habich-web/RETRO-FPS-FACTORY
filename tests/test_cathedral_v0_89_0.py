from pathlib import Path
source=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "const double vaultSpring=r.ceil" in source
assert "vaultSpring-.18" in source
assert "strength*light.green*.28f" in source
