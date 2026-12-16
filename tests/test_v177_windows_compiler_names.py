from pathlib import Path
import re
s=(Path(__file__).resolve().parents[1]/"engine/src/renderer.cpp").read_text()
a=s.index("constexpr double kBearingWall=3.86;");b=s.index("// Vault ribs are tied",a);r=s[a:b]
assert not re.search(r"\b(?:const\s+double|double)\s+(?:near|far)\s*=",r)
assert "const double innerBearing=kBearingWall-.018*course;" in r
assert "const double outerBearing=kBearingEdge-.038*course;" in r
assert "const double lo=sign<0?-outerBearing:innerBearing;" in r
assert "const double hi=sign<0?-innerBearing:outerBearing;" in r
print("PASS: MSVC near/far macro collision eliminated in cathedral bearing course")
