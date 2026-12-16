from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def test_pitch_is_capture_only():
    src=(ROOT/'engine/src/sector_demo.cpp').read_text()
    assert '--capture-pitch-deg' in src
    assert '!capturePath.empty()?capturePitchDegrees' in src
    assert '68.0' in src
def test_upward_views_preserve_original_eight():
    src=(ROOT/'tools/capture_cathedral_views.py').read_text()
    assert 'for yaw in (0,90,180,270)' in src
    assert 'for yaw in (0,180)' in src
    assert 'upward_captures' in src and 'pitch38.bmp' in src
def test_package_checks_and_includes_upward_views():
    src=(ROOT/'tools/package_cathedral_reports.py').read_text()
    assert 'four roof-facing captures incomplete' in src
    assert 'roof-facing capture hash mismatch' in src
    assert "views.get('upward_captures',[])" in src
