from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
start=s.index("// v1.54: one ceiling composition owns")
end=s.index("// v1.29: suspended galleries",start)
section=s[start:end]
assert section.count("const int roofOwner=dominantRoofFootprint(w,x,y);")==1
assert "if(roofOwner==0)\n    drawProceduralLuminaire" in section
assert "if(roofOwner==9)" in section and "else if(roofOwner==7)" in section and "else if(roofOwner==5)" in section
assert "drawVaultedCeiling" in section and "drawComposedCeiling" in section
print("PASS: per-tile luminaire excluded from chamber roof assemblies")
