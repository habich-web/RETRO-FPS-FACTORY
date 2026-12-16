from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/renderer.cpp").read_text()
a=s.index("// v2.59.81: Deep pilaster vertical silhouette.")
b=s.index("} // end distance-gated exposed-face wall etching",a)
block=s[a:b]
assert block.count("glBegin(GL_LINES)")==6, block.count("glBegin(GL_LINES)")
assert block.count("glEnd();")==6, block.count("glEnd();")
assert "v2.485: batch default-width catchlights" in block
assert "const float warm=" in block
assert "glLineWidth(4.f)" in block and "glLineWidth(3.f)" in block
assert "glColor3f(shade*.87f" in block
print("PASS v2.485 wall-line batching: six matched begin/end passes, preserved line widths and colors")
