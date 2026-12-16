from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
def test_wall_anchor():
 assert "const sector::V wallDelta=wallMid-assemblyCenter;" in s
 assert "const double engagedDepth=wallSide*(wallDepth-.24);" in s
def test_ceiling_safety():
 assert "std::min(room.ceil-.20,ribBase+.16)" in s
def test_ab_isolation():
 assert s.index("if(!hideAssemblyMeshes){") < s.index("v2.59.281: real wall-to-bay connections") < s.index("glPopMatrix();",s.index("v2.59.281: real wall-to-bay connections"))
def test_not_filled_wall():
 assert "masonryBlock(0.0,engagedDepth,ribBase,ribTop,span+.17,.12)" in s
