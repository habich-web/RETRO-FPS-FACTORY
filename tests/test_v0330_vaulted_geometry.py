from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
def test_vault_function_is_reusable():
    assert 'void drawVaultedCeiling(const World& w' in s
    assert 'drawVaultedCeiling(w,x,y,combat.profile.palette,sectorLight);' in s
def test_vault_respects_walkable_and_outdoor():
    assert "outdoor(w,x,y)||spatialZone(w,x,y)!=1||w.rows[y][x]!='.'" in s
    assert "w.solid(x+ox,y+oy)||outdoor(w,x+ox,y+oy)" in s
def test_vault_has_volumetric_geometry():
    body=s.split('void drawVaultedCeiling(',1)[1].split('void drawComposedCeiling(',1)[0]
    assert 'architecturalBox(' in body and 'for(int i=0;i<8;++i)' in body
    assert 'unsigned(palette)*83492791u' in body
