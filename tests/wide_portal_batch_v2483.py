from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
p=s[s.index("void drawWideRoomTransition("):s.index("void drawDoorPortal(")]
assert "std::vector<MasonryBox> masonry" in p
assert "masonry.reserve(96)" in p
assert "emitArchitecturalTexturedBox(box.x0" in p
assert p.count("glBegin(GL_QUADS)")==1
assert "architecturalTexturedBox(" not in p
assert "portalVoussoir(" in p and "portalSpandrel(" in p
assert "glBindTexture(GL_TEXTURE_2D,previousTexture)" in p
assert "if(!textureWasEnabled)glDisable(GL_TEXTURE_2D)" in p
assert "masonryColor(r,g,b); // non-box" not in p
print("PASS wide transition batched opaque masonry, preserved arch primitives and GL state")
