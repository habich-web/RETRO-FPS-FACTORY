from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
def test_adaptive_clearance():
 assert "minimumThresholdDepth=.25" in s
 assert "for(int iteration=0;iteration<12;++iteration)" in s
 assert "thresholdFootprintInside(candidate)" in s
 assert "validDepth-.005" in s
 assert "safeDepth*=.5" not in s
def test_unsafe_minimum_is_suppressed():
 assert "!thresholdFootprintInside(minimumThresholdDepth)" in s
 assert "safeDepth=0.;" in s
 assert s.index("safeDepth=0.;")<s.index('PrimitivePassScope thresholdPass')
