from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
SOURCE=(ROOT/'engine/src/sector_demo.cpp').read_text()

def test_gothic_masonry_overrides_oxidized_metal():
    assert 'const bool basalt=gothicMasonryRoom || mat==6;' in SOURCE
    assert 'const bool metal=mat==7 && !gothicMasonryRoom;' in SOURCE
    assert 'gothicMasonryRoom && mat!=7' not in SOURCE

def test_industrial_metal_remains_available():
    assert 'metal?art.metal' in SOURCE
    assert 'gothicMasonryRoom=gothicMasonryRoom||cathedralEdge;' in SOURCE

def test_wall_audit_and_capture_remain():
    assert 'wallAudit().emit(a,b,lowA,lowB,hiA,hiB,mat);' in SOURCE
    assert 'RETRO_FPS_WALL_INDEX' in SOURCE
