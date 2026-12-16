from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
assert "constexpr GLfloat kAtmosphereStart=16.f;" in s
assert "constexpr GLfloat kAtmosphereEnd=48.f;" in s
assert "glFogf(GL_FOG_START,kAtmosphereStart)" in s
assert "glFogf(GL_FOG_END,kAtmosphereEnd)" in s
assert "glClearColor(skyR,skyG,skyB,1.f)" in s
assert "glFogf(GL_FOG_START,9.f);glFogf(GL_FOG_END,30.f);" not in s
assert "constexpr double visibleRadius=36.0;" in s
print("PASS: fog extends past visibility radius and clear color matches fog tint")
