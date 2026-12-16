from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
b=s[s.index("bool roomUsesAdaptiveVault("):s.index("sector::V roomFacingNormal",s.index("bool roomUsesAdaptiveVault("))]
def test_closed_chain_checked_before_intersections():
 assert b.index("std::hypot(wall.b.x-next.a.x") < b.index("const auto orientation=")
def test_reject_zero_length_and_open_chain():
 assert "std::hypot(wall.a.x-wall.b.x" in b
 assert "std::hypot(wall.b.x-next.a.x" in b
def test_no_duplicate_chain_scan():
 assert b.count("std::hypot(wall.b.x-next.a.x")==1
