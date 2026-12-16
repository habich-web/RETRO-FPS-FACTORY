from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
R=(ROOT/'engine/src/renderer.cpp').read_text()
L=(ROOT/'engine/include/procedural_lighting.hpp').read_text()
def test_luminaires_use_matching_light_lattice():
 assert 'x%7!=3||y%7!=3' in R
 assert 'const double cx=x+.5,cz=y+.5' in R
 assert 'const float px=(gx+.5f)*cell' in L
 assert 'constexpr int cell=7' in L
def test_fixture_is_real_geometry_and_guarded():
 assert 'if(w.solid(x,y)||outdoor(w,x,y))return;' in R
 assert 'architecturalBox(cx-.20,roof-.12' in R
 assert 'drawProceduralLuminaire(w,x,y,unsigned(combat.profile.palette));' in R
def test_launcher_preserved():
 assert (ROOT.parent/'START_HERE.bat').exists()
 assert (ROOT/'START_HERE.bat').exists()
