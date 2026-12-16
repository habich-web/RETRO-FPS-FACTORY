from pathlib import Path
p=Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp"
s=p.read_text()
assert "v1.00.0: high clerestory gallery" in s
assert "galleryTop>galleryBottom+.7" in s
assert "wall.neighbor>=0)continue" in s
assert s.count("// v1.00.0: high clerestory gallery")==1
print("PASS: clerestory geometry integration source invariants")
