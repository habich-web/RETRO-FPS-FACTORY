from pathlib import Path
p=Path(__file__).resolve().parents[1]
s=(p/"engine/src/renderer.cpp").read_text()
body=s[s.index("void renderScene("):]
def test_single_frame_clock():
 assert body.count("SDL_GetTicks()") == 1
 assert "const unsigned frameTicks=SDL_GetTicks();" in body
 assert body.count("frameTicks") >= 7
def test_version():
 assert (p/"VERSION.txt").read_text().strip()=="0.49.0"
