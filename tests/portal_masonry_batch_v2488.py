from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
portal=s[s.index("void drawDoorPortal("):s.index("// v0.53: keep the door portal state")]
assert "std::vector<PortalStone> portalStones" in portal
assert "portalStones.reserve(64)" in portal
assert "emitArchitecturalTexturedBox(stone.x0" in portal
assert "glColor3f(r,g,b); // arch triangles" in portal
assert "portalColor(r,g,b); // arch triangles" not in portal
assert "architecturalTexturedBox(" not in portal[portal.index("if(portal.valid){"):]
assert portal.count("portalBox(")>=10
assert portal.count("portalVoussoir(")>=1
print("PASS: portal masonry is batched with per-stone tint; curved arch geometry retained")
