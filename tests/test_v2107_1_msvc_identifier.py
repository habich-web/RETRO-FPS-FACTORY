from pathlib import Path
import re

def test_msvc_reserved_near_not_used_as_identifier():
    src = (Path(__file__).resolve().parents[1] / "engine/src/sector_demo.cpp").read_text()
    assert not re.search(r"\b(?:auto|bool|int|float|double)\s+near\s*(?:=|\()", src)
    assert "const auto endpointsClose=[]" in src
    assert src.count("endpointsClose(") == 4
