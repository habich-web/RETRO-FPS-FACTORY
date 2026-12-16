from pathlib import Path
import subprocess, tempfile, shutil
ROOT=Path(__file__).resolve().parents[1]

def test_native_collision_and_stairs():
    compiler=shutil.which('g++') or shutil.which('clang++')
    if not compiler:
        import pytest;pytest.skip('C++ compiler unavailable')
    source=r"""
#include "world.hpp"
#include "player.hpp"
#include <cassert>
#include <cmath>
int main(){
 World w{{"##########","#...W....#","#........#","#..sCS...#","#........#","##########"}};
 assert(w.canOccupy(2.5,1.5,.2));
 assert(!w.canOccupy(4.5,1.5,.2));
 assert(!w.canOccupy(3.85,1.5,.2));
 assert(w.canOccupy(4.5,2.5,.2));
 assert(!w.canOccupy(.15,2.5,.2));
 assert(!w.canOccupy(3.83,1.83,.25));
 assert(w.canTraverse(2.9,3.5,3.02,3.5,.2));
 assert(!w.canTraverse(3.5,2.5,4.5,3.5,.2));
 Player p; p.x=3.3;p.y=1.5;p.yaw=0;
 for(int i=0;i<30;++i)p.move(w,1,0,.05);
 assert(p.x<=3.801 && p.x>=3.3);
 assert(std::abs(p.y-1.5)<1e-6);
}
"""
    with tempfile.TemporaryDirectory() as td:
        file=Path(td)/'test.cpp';file.write_text(source)
        exe=Path(td)/'collision_test'
        subprocess.run([compiler,'-std=c++17','-Wall','-Wextra','-Werror','-I',str(ROOT/'engine/include'),str(file),str(ROOT/'engine/src/world.cpp'),str(ROOT/'engine/src/player.cpp'),'-o',str(exe)],check=True,capture_output=True,text=True)
        subprocess.run([str(exe)],check=True,capture_output=True,text=True)

def test_collision_api_present():
    assert 'canTraverse(' in (ROOT/'engine/src/player.cpp').read_text()
    assert 'canOccupy(' in (ROOT/'engine/src/world.cpp').read_text()
