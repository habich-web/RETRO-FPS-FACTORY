from pathlib import Path
import re
source = (Path(__file__).resolve().parents[1] / "engine/src/sector_demo.cpp").read_text()
start = source.index("void architecture(")
end = source.index("// v0.65:", start)
first = source[start:end]
second = source[end:source.index("void ", end)]
assert "const std::vector<sector::Door>& doors" in first
assert "door.otherRoom==static_cast<int>(index)&&door.otherWall==static_cast<int>(j)" in first
assert "wall.neighbor>=0 || doorway" in first
assert "wall.neighbor>=0 || doorway" in second
assert "game.factorySeed,game.doors" in source
print("PASS: doorway ornaments excluded on both sides of portal in both wall decoration passes")
