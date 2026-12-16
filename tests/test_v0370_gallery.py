from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from multifloor import make_upper,upper_connected

def test_gallery_blueprint_reproducible_and_connected():
    ground='\n'.join(['#'*21]+['#'+'.'*19+'#' for _ in range(19)]+['#'*21])+'\n'
    for seed in range(30):
        deck=make_upper(ground,seed)
        assert deck==make_upper(ground,seed)
        assert upper_connected(deck)
        assert 'B' in deck and 'T' in deck and 'A' in deck
        assert len(deck.splitlines())==21
        assert ground.splitlines()[0]=='#'*21

def test_no_room_is_safe_to_place():
    assert set(make_upper('#'*21+'\n',12))=={'#','\n'}

def test_renderer_gallery_hook_exists():
    src=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
    assert 'void drawSuspendedGallery(' in src
    assert 'drawSuspendedGallery(w,x,y,combat.profile.palette,sectorLight);' in src
