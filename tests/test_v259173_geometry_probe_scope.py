from pathlib import Path
import re

s = (Path(__file__).resolve().parents[1] / "engine/src/renderer.cpp").read_text()
assert s.count("int geometryProbeMode(){") == 1
assert "int geometryProbeMode();" not in s
assert s.index("int geometryProbeMode(){") < s.index("void vertex(")
assert s.count("geometryProbeMode()==1") >= 1
assert s.count("geometryProbeMode()==2") >= 2
print("PASS geometry probe has a single definition in the renderer anonymous namespace")
