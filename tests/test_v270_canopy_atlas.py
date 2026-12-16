from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
a=s.index("if(roomHasVaultCanopy(r) &&")
b=s.index("// v2.59.228: SINGLE-OWNER",a)
section=s[a:b]
assert "glBindTexture(GL_TEXTURE_2D,art.basalt);" in section
assert "glBindTexture(GL_TEXTURE_2D,art.ceiling);" not in section
print("PASS: four-sided Gothic vault uses cathedral masonry atlas")
