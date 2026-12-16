from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("// v1.34: chamber-scale ashlar coursing")
b=s.index("// v1.37: coordinated vault/rib depth",a)
t=s[a:b]
assert "kStoneCourses=12" in t and "kCourseSegments=48" in t
assert "vaultHeight(a,fixed)-.0015" in t
assert "vaultHeight(fixed,a)-.0015" in t
assert "glBegin(GL_LINES)" in t and "glEnd();" in t
assert "if(cullingWasEnabled)glEnable(GL_CULL_FACE)" in t
print("PASS: vault-conforming ashlar course geometry")
