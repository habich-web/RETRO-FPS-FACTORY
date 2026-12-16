"""Guard ordered cathedral quad streaming and its draw-state boundaries."""
from pathlib import Path
import hashlib
import re
s=Path(__file__).resolve().parents[1].joinpath("engine/src/renderer.cpp").read_text()
a=s.index("void drawMonumentalCathedral(");b=s.index("// v0.37: suspended architectural galleries",a);s=s[a:b]
assert "bool stoneBatchOpen=false" in s
assert s.count("beginStoneBatch();")==3
assert s.count("glBegin(GL_QUADS)")==1
assert "glGetFloatv" not in s
assert "shade(.76f)" in s and "shade(1.08f)" in s and "shade(.49f)" in s
assert "flushStoneBatch();glBegin(GL_TRIANGLES)" in s
assert "flushStoneBatch();glBegin(GL_LINES)" in s
assert s.index("flushStoneBatch();\n const GLboolean") < s.index("glIsEnabled(GL_CULL_FACE)")
assert s.rstrip().endswith("flushStoneBatch();\n}")
sector=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
course=sector.split("auto slopedVaultCourse=",1)[1].split("// v2.247:",1)[0]
assert course.count("glBegin(GL_QUADS);")==1
assert course.count("glEnd();")==1
assert course.index("return false;") < course.index("glBegin")
assert course.index("glEnd();") > course.rindex("glVertex3d")
# Freeze the pre-batching geometry, color expressions, guards and their order.
commands=re.sub(r"//[^\n]*", "", course)
commands=re.sub(r"glBegin\(GL_QUADS\);|glEnd\(\);|\s+", "", commands)
assert hashlib.sha256(commands.encode()).hexdigest()=="9ffb377a589980e293074a8e3950686596737ac5774599e875a91cbdd272d6e6"
print("PASS cathedral ordered stone/beam/rib batching")
