from pathlib import Path
import subprocess, tempfile, shutil, sys
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'generator'))
from generate import generate,collision_safe_route

def test_shared_architecture_native():
    c=shutil.which('g++') or shutil.which('clang++')
    if not c:
        import pytest;pytest.skip('native C++ compiler unavailable')
    code=r'''
#include "architecture_collision.hpp"
#include "player.hpp"
#include <cassert>
int main(){
 World w{{"###########","#.........#","#.........#","#.........#","#.........#","#.........#","#.........#","#.........#","#.........#","#.........#","###########"}};
 auto solids=architectureSolids(w,6,6);assert(!solids.empty());
 assert(!w.canOccupy(6.5,6.5,.2));
 assert(w.canOccupy(5.5,6.5,.2));
 World door{{"#######","#.....#","###.###","#.....#","#######"}};
 assert(door.canOccupy(3.5,2.5,.2));
 assert(door.canTraverse(3.5,1.5,3.5,2.5,.2));
 World win{{"#######","#..W..#","#.....#","#######"}};
 assert(!win.canOccupy(3.5,1.5,.2));
}
'''
    with tempfile.TemporaryDirectory() as td:
        f=Path(td)/'test.cpp';f.write_text(code)
        exe=Path(td)/'test'
        subprocess.run([c,'-std=c++17','-Wall','-Wextra','-Werror','-I',str(ROOT/'engine/include'),str(f),str(ROOT/'engine/src/world.cpp'),str(ROOT/'engine/src/player.cpp'),'-o',str(exe)],check=True,capture_output=True,text=True)
        subprocess.run([str(exe)],check=True,capture_output=True,text=True)

def test_map_route():
    for seed in range(8):
        rows=generate(seed,25)
        assert rows
        assert collision_safe_route(["#####","#...#","#.#.#","#...#","#####"],(1,1),(3,3))
        assert not collision_safe_route(["#####","#.#.#","#####","#.#.#","#####"],(1,1),(3,3))

def test_render_collision_shared_definition():
    s=(ROOT/'engine/src/renderer.cpp').read_text()
    assert 'architectureSolids(w,x,y)' in s
    assert 'architecturalTexturedBox(b.x0,b.z0,b.y0,b.x1,b.z1,b.y1)' in s
