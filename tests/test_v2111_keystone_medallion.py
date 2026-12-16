from pathlib import Path
SRC = Path(__file__).resolve().parents[1] / "engine/src/sector_demo.cpp"

def test_keystone_medallion_present():
    s = SRC.read_text()
    assert "v2.111: A pair of concentric" in s
    assert "constexpr int facets=12" in s
    assert "if(half>.85 && apex>shoulder+.85 && std::isfinite(apex))" in s

def test_keystone_and_pilasters_preserved():
    s = SRC.read_text()
    assert "v2.110: Raised keystone" in s
    assert "paired three-dimensional pilasters" in s
