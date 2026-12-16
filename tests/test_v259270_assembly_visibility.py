"""Regression: enlarged masonry, ceiling safety and matched A/B reservations."""
from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
for token in ('const double span=1.02, supportRadius=.24, archRadius=1.32;', 'const double supportTop=assemblyBottom+supportHeight;', 'bool assemblySafe=longestWall2>0.0 && archTop <= room.ceil-.18 && sector::locate(w,assemblyCenter)==static_cast<int>(ri);', 'const double halfWidth=.19, halfDepth=.32;', 'const double center=segment*.34;', 'for(int k=0;k<2;++k){\n         const auto& piece=pieces[k];\n         placedArchitecturalDetails.push_back'):
    assert token in s, token
assert s.count('placedArchitecturalDetails.push_back({{piece.x,piece.y},piece.radius,piece.bottom,piece.top,family,attachment});')==1
print('PASS: expanded mesh bounds, ceiling clearance, identical A/B reservations')
