from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
def test_boundary_crossing_guard():
 assert "thresholdEdgeCrossesBoundary" in s
 assert "thresholdEdgeCrossesBoundary(base,point)" in s
 assert "thresholdEdgeCrossesBoundary(wall.a+offset,wall.b+offset)" in s
 assert s.index("thresholdEdgeCrossesBoundary") < s.index("PrimitivePassScope thresholdPass")
def test_crossings_are_strict_and_finite():
 assert "std::isfinite(o1)" in s and "std::isfinite(o4)" in s
 assert "o1>1e-9&&o2< -1e-9" in s
