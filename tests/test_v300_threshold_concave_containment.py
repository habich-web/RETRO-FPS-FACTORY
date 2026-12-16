from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
def test_concave_threshold_guard():
 assert "insideThresholdRoom" in s
 assert "thresholdFootprintInside" in s
 assert "!thresholdFootprintInside(safeDepth)" in s
 assert s.index("thresholdFootprintInside(safeDepth)") < s.index("PrimitivePassScope thresholdPass")
def test_room_boundary_finite_checks():
 assert "!std::isfinite(a.x)||!std::isfinite(a.y)" in s
 assert "for(int i=0;i<=8;++i)" in s
