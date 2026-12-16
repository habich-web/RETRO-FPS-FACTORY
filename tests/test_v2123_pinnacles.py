from pathlib import Path
SRC=Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp"
s=SRC.read_text()
def test_pinnacles_are_backed_and_bounded():
    block=s.split("// v2.123: paired wall-owned pinnacles")[1].split("// v2.118:")[0]
    assert "panelHigh-archivoltApex>.28" in block
    assert "tipLimit=panelHigh-.075" in block
    assert "frameHalf-.12" in block
    assert "for(int side=-1;side<=1;side+=2)" in block
    assert "segment(post-along*.070,shaftTop,post,peak" in block

def test_earlier_tracery_retained():
    for marker in ("v2.117: backed Gothic lancet", "v2.120: three-dimensional blind-arcade", "v2.122: monumental stepped wall-bay cornice"):
        assert marker in s
