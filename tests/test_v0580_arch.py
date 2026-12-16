from pathlib import Path

def test_architecture_silhouette():
    src=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
    assert 'v0.58: unmistakable stepped techno-gothic portal silhouette' in src
    assert 'wallMountedBox(x,y,face,.39,.61,.237,.259,.88,.94)' in src
    assert 'wallMountedBox(x,y,face,.465,.535,.275,.283,.84,.91)' in src

def test_existing_door_code_retained():
    src=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
    assert 'drawCathedralPowerBays(w,x,y,combat.profile.palette,shade*sectorLight)' in src
