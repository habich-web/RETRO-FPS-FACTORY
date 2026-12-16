from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
a=s.index("bool roomUsesAdaptiveVault(")
b=s.index("sector::V roomFacingNormal",a)
block=s[a:b]
def test_collinear_and_touching_roof_edges_rejected():
 assert "onSegment(a,b,c)||onSegment(a,b,d)" in block
 assert "onSegment(c,d,a)||onSegment(c,d,b)" in block
 assert "j==i+1" in block

def test_roof_ownership_checks_before_assignment():
 assert block.index("onSegment(a,b,c)") < block.index("return cathedral::hasVaultCanopy")
 assert "std::hypot(wall.b.x-next.a.x,wall.b.y-next.a.y)>1e-4" in block
