"""v0.9.85 mandatory procedural and physical regression tests."""
import pathlib,subprocess,sys,shutil,tempfile
ROOT=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'generator'))
from generate import generate,collision_safe_route

def test_generated_maps_radius_safe():
    for size in (15,25,35):
        for seed in range(1,21):
            level,exit_pos,_=generate(seed,size)
            rows=level.splitlines()
            assert collision_safe_route(rows,(1,1),exit_pos,.20),(seed,size)

def test_native_shared_geometry():
    cc=shutil.which('g++') or shutil.which('clang++')
    if not cc:
        import pytest;pytest.skip('native C++ compiler unavailable')
    with tempfile.TemporaryDirectory() as td:
        exe=pathlib.Path(td)/'fixture_test'
        subprocess.run([cc,'-std=c++17','-O2','-I'+str(ROOT/'engine/include'),str(ROOT/'tests/unified_collision_v0984.cpp'),str(ROOT/'engine/src/world.cpp'),'-o',str(exe)],check=True)
        maps=[]
        for seed in range(1,11):
            folder=pathlib.Path(td)/str(seed)
            subprocess.run([sys.executable,str(ROOT/'generator/generate.py'),'--seed',str(seed),'--size','25','--out',str(folder)],check=True,capture_output=True)
            maps.append(str(folder/'level.txt'))
        subprocess.run([str(exe),*maps],check=True)

def test_shared_render_and_collision_contract():
    renderer=(ROOT/'engine/src/renderer.cpp').read_text()
    world=(ROOT/'engine/src/world.cpp').read_text()
    header=(ROOT/'engine/include/architecture_collision.hpp').read_text()
    assert 'architectureSolids(w,x,y)' in renderer
    assert 'architectureSolids(*this,x,y)' in world
    assert 'small wall-side fixtures' in header
