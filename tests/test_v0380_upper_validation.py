import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'generator'))
from multifloor import make_upper, upper_connected, upper_statistics
import pytest

def test_deterministic():
    level=('\n'.join(['#'*19]+['#'+'.'*17+'#']*17+['#'*19])+'\n')
    a=make_upper(level,123)
    assert a==make_upper(level,123)
    assert upper_connected(a)
    stats=upper_statistics(a)
    assert stats['bridge_tiles']>0 and stats['balcony_tiles']>0
    assert stats['width']==19 and stats['height']==19

def test_rejects_bad_shape():
    with pytest.raises(ValueError): make_upper('###\n##', 1)
    with pytest.raises(ValueError): upper_statistics('##\n#')

def test_rejects_unknown_tile():
    with pytest.raises(ValueError): upper_statistics('X#\n##')
