from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("void drawMonumentalCathedral(");b=s.index("\nvoid ",a+10);r=s[a:b]
assert "constexpr double kRibReach=4.42;" in r
assert "const double a=-kRibReach+2.*kRibReach*segment/kRibSegments;" in r
assert "const double h=std::min({surfaceAt(a),surfaceAt((a+b)*.5),surfaceAt(b)})-kRibInset;" in r
assert "constexpr double kRibProjection=.046;" in r
assert "const double a=-3.75+7.5*segment/kRibSegments;" not in r
print("PASS: rib reaches perimeter and samples endpoints/midpoint for vault attachment")
