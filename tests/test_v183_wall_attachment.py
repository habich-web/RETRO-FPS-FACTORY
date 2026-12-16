from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s[s.index("void drawArchitecture("):s.index("void drawMonumentalRelief(")]
b=s[s.index("void drawCathedralPowerBays("):s.index("void drawRenaissanceFacade(")]
assert "if(zone==3 && (h+face*7u)%3u==0u)" not in a
assert "wallMountedBox(x,y,face,.23,.77,.232,.237,.24,.80)" in b
assert "if(w.solid(nx,ny))continue;" in b
assert "if(gArchitectureDiagnosticMode!=2)" in s
print("PASS: no fake threshold doors; wall Gothic bays backed and face-anchored")
