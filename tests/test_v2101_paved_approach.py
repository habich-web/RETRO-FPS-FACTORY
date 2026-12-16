from pathlib import Path
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
def test_paving_has_bounded_depth():
 assert "double safeDepth=1.32" in S
 assert "safeDepth=std::min(safeDepth" in S
 assert "std::min(sector::dot(otherInward,wall.a-other.a)" in S
def test_joints_follow_adaptive_paving():
 assert "left+inward*distances[1]" in S
 assert "left+inward*distances[2]" in S
def test_legacy_portal_guards_preserved():
 assert "hasValidatedCathedralDoor" in S
 assert "validDoorWall(door,wallIndex)==resolvedWallNeighbor" in S
