from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "glBindTexture(GL_TEXTURE_2D,gothicMasonryRoom?art.basalt:((theme&1)?art.wallAlt:art.wall));" in s
assert "const bool basalt=mat==6 || (gothicMasonryRoom && mat!=7)" in s
assert "if(wall.neighbor>=0 || doorway)continue;" in s
print("PASS: Gothic architectural ornament defaults to masonry atlas and retains door-aware skip")
