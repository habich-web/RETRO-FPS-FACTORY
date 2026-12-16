from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
part=s[s.index("// v1.47: coordinated Gothic clerestory"):s.index("// v1.32: continuous chamber-scale vault soffit.")]
assert "kLancetWall=3.86" in part and "kBayPitch" in part
assert "for(int side=0;side<4;++side)" in part
assert "for(int pane=-1;pane<=1;++pane)" in part
assert "if(amber)glColor3f" in part and "architecturalBox" in part
print("PASS: v1.47 clerestory source contracts")
