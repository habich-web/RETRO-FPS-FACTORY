from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("// v1.61: deterministic, chamber-local ashlar color variation.")
b=s.index("glDisable(GL_TEXTURE_2D);",a)
r=s[a:b]
assert "unsigned stoneSequence=seed ^ 0x9e3779b9u;" in r
assert "stoneSequence^=stoneSequence<<13;" in r
assert "stoneSequence^=stoneSequence>>17;" in r
assert "stoneSequence^=stoneSequence<<5;" in r
assert "const float grain=.955f+.09f*float(stoneSequence&1023u)/1023.f;" in r
assert "const float surface=shade*grain;" in r
assert "SDL_GetTicks" not in r
print("PASS: seeded cathedral stone material variation is bounded and frame-independent")
