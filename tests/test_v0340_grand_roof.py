from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
def test_multi_cell_span_integrated():
 assert 'void drawGrandRoofSpan(const World& w' in s
 assert 'drawGrandRoofSpan(w,x,y,combat.profile.palette,sectorLight);' in s
def test_spans_use_safe_footprints():
 assert 'x+2>=w.width()||y+2>=w.height()' in s
 assert "w.solid(tx,ty)||outdoor(w,tx,ty)||w.rows[ty][tx]!='.'" in s
def test_multiple_profiles_and_light():
 body=s.split('void drawGrandRoofSpan(',1)[1].split('void drawComposedCeiling(',1)[0]
 assert 'style==0?' in body and 'style==1?' in body
 assert 'std::clamp(light,.25f,1.15f)' in body
 assert 'architecturalBox(' in body
