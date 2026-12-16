from pathlib import Path
s= (Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
start=s.index("if(roomHasVaultCanopy(r) && !(std::getenv")
end=s.index("for(int y=0;y<segments;++y)",start)
section=s[start:end]
assert "glBindTexture(GL_TEXTURE_2D,art.basalt);" in section
assert "glBindTexture(GL_TEXTURE_2D,art.ceiling);" not in section
assert "if(ceiling&&(roomHasVaultCanopy(r)||roomUsesAdaptiveVault(r)))return;" in s
print("PASS canopy uses Gothic stone atlas; overlapping planar ceiling excluded")
