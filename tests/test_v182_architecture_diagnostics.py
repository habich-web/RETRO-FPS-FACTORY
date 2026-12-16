from pathlib import Path
r=Path(__file__).resolve().parents[1]
s=(r/"engine/src/renderer.cpp").read_text()
m=(r/"engine/src/main.cpp").read_text()
assert "if(gArchitectureDiagnosticMode!=2){" in s
assert "glPolygonMode(GL_FRONT_AND_BACK,GL_LINE)" in s
assert "glPolygonMode(GL_FRONT_AND_BACK,GL_FILL)" in s
assert "SDL_SCANCODE_F8" in m and "SDL_SCANCODE_F9" in m
assert "setArchitectureDiagnosticMode" in (r/"engine/include/renderer.hpp").read_text()
print("PASS: architectural visibility diagnostics wired")
