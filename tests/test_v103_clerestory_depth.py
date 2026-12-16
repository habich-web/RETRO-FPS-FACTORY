from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "v1.03.0: three individually recessed, pointed clerestory lights" in s
assert "if(galleryTop>galleryBottom+.48)" in s
assert "if(lightShoulder>lightBottom+.18 && lightHalf>.07)" in s
assert "const sector::V rear=axis-inward*.045" in s
assert "const sector::V face=axis+inward*.065" in s
assert "glBegin(GL_TRIANGLES)" in s
assert s.count("v1.03.0: three individually recessed")==1
print("PASS: clerestory depth, geometry and decorative placement source checks")
