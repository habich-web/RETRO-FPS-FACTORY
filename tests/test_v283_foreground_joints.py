from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
a=s.index("// v2.283: mortar joints must be on the visible foreground face")
b=s.index("for(int lane=-1;lane<=1;++lane)",a)
section=s[a:b]
assert "jointFace=face-inward*.012" in section
assert "course<8" in section
assert "course%2?.18:0." in section
assert "auditedBegin(GL_QUADS)" in section
assert s.index("// v2.282: this foreground backing")<a
print("PASS foreground_joint_continuity")
