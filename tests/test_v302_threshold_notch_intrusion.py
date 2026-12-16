from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
def test_intrusion_checks_before_gl_state():
 assert "intrudesIntoThreshold" in s
 assert s.index("intrudesIntoThreshold")<s.index('PrimitivePassScope thresholdPass')
def test_notch_tip_and_midpoint_coverage():
 assert "intrudesIntoThreshold(boundary.a)" in s
 assert "intrudesIntoThreshold(boundary.b)" in s
 assert "intrudesIntoThreshold((boundary.a+boundary.b)*.5)" in s
def test_exclude_entrance_and_limit_depth():
 assert "boundaryIndex==wallIndex" in s
 assert "forward<=depth+1e-7" in s
