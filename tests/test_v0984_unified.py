"""v0.9.84: native C++ fixture, bullet and radius-aware map navigation checks."""
import pathlib
import shutil
import subprocess
import sys
import tempfile

ROOT=pathlib.Path(__file__).resolve().parents[1]

def test_native_geometry_and_generated_routes():
    compiler=shutil.which('g++') or shutil.which('clang++')
    if compiler is None:
        import pytest
        pytest.skip('Native compiler unavailable; Windows CTest runs the same native test')
    with tempfile.TemporaryDirectory() as temp:
        temp=pathlib.Path(temp)
        exe=temp/'unified_collision'
        subprocess.run([compiler,'-std=c++17','-O2',f'-I{ROOT / "engine/include"}',
                        str(ROOT/'tests/unified_collision_v0984.cpp'),
                        str(ROOT/'engine/src/world.cpp'),'-o',str(exe)],check=True)
        maps=[]
        for seed in range(1,11):
            folder=temp/f'map{seed}'
            subprocess.run([sys.executable,str(ROOT/'generator/generate.py'),
                            '--seed',str(seed),'--size','25','--out',str(folder)],check=True,capture_output=True)
            maps.append(str(folder/'level.txt'))
        subprocess.run([str(exe),*maps],check=True)

def test_shared_geometry_is_rendered_and_physically_tested():
    header=(ROOT/'engine/include/architecture_collision.hpp').read_text()
    renderer=(ROOT/'engine/src/renderer.cpp').read_text()
    world=(ROOT/'engine/src/world.cpp').read_text()
    assert 'architectureSolids(w,x,y)' in renderer
    assert 'architectureSolids(*this,x,y)' in world
    assert 'machinery: plinth' in header and 'storage: two spaced racks' in header
    assert 'precision::segmentBox' in world and 'circleHitsBox' in world
