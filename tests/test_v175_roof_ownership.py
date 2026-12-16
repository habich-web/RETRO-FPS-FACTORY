from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
start=s.index("void renderScene(")
r=s[start:]
assert "const int roofOwner=resolvedRoof[static_cast<size_t>(y)*roofWidth+x];" in r
assert "if(roofOwner==0 && !outdoor(w,x,y))" in r
assert "if(roofOwner==9){if(x%9==4 && y%9==4)drawMonumentalCathedral" in r
assert "if(roofOwner==0)\n    drawProceduralLuminaire" in r
assert r.count("const int roofOwner=resolvedRoof[static_cast<size_t>(y)*roofWidth+x];")==1
print("PASS: base ceiling suppressed under owned cathedral roofs")
