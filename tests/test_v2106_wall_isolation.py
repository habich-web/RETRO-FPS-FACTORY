from pathlib import Path
SRC=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()

def test_wall_index_filter_is_opt_in():
    assert 'std::getenv("RETRO_FPS_WALL_INDEX")' in SRC
    assert 'int diagnosticWallIndex=-1;' in SRC

def test_invalid_values_do_not_filter():
    assert "parsed<=static_cast<long>(std::numeric_limits<int>::max())" in SRC
    assert 'parsed>=0' in SRC

def test_filter_is_limited_to_wall_pass():
    assert 'wallIndex!=static_cast<size_t>(diagnosticWallIndex))continue;' in SRC
    assert 'PrimitivePassScope pass("wall_or_portal")' in SRC
