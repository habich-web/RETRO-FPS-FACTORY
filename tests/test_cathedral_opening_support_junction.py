"""Compile the changed production decisions without an SDL or GL context."""
from pathlib import Path
import tempfile
import unittest
from cathedral_behavior import compiler_environment, checked_run, section

ROOT = Path(__file__).resolve().parents[1]


class CathedralOpeningSupportJunction(unittest.TestCase):
    def test_production_geometry_decisions(self):
        source = (ROOT / 'engine/src/sector_demo.cpp').read_text()
        doors = section(source, 'static bool isDoorWall(', 'static bool isGothicMasonryKind(')
        support = section(source, 'for(size_t supportWall=0;', '       const sector::V mid=(edge.a+edge.b)*.5;')
        opening = section(source, '   const double portalTop=fullHeightSeam?', '   const double seamLowerBound=')
        fit = section(source[source.rindex('    cathedral::SeamFit fit;'):], '    cathedral::SeamFit fit;', '    b0=std::max(seamLowerBound,b0-fit.lowerDrop);')
        program = r'''
#include <algorithm>
#include <cmath>
#include <vector>
#include <cassert>
#include "sector_game.hpp"
#include "cathedral_geometry.hpp"
DOORS
void checkGeometry(){
 sector::Room vaultRoom;
 for(int k=0;k<4;++k){sector::Wall edge;edge.a={0,0};edge.b={4,0};edge.neighbor=-1;vaultRoom.walls.push_back(edge);}
 vaultRoom.walls[3].neighbor=1;
 struct {std::vector<sector::Door> doors;} game;
 sector::Door door;door.room=0;door.wall=0;door.otherRoom=0;door.otherWall=1;game.doors.push_back(door);
 size_t roomIndex=0;int accepted=0;
 SUPPORT
 ++accepted;
 }
 assert(accepted==1); // Neither face of a closed door can acquire a vault pier.
 sector::Wall wall,back;auto reciprocalIt=&back;
 for(bool fullHeightSeam:{false,true})for(bool reverse:{false,true}){
 wall.lintel=reverse?3.03:3.;back.lintel=reverse?3.:3.03;double sharedCeiling=6.;
 OPENING
 assert(std::abs(portalTop-(fullHeightSeam?6.:3.03))<1e-9);
 }
 // A narrow bend at a verification-only station used to escape the fit.
 double c0=0.,c1=1.,b0=5.,b1=5.,sealedTop0=8.,sealedTop1=8.;
 int spandrelInvalidRejected=0;
 auto lowerAt=[](double t){return 5.-.06*std::exp(-std::pow((t-1./32.)/.005,2));};
 auto upperAt=[](double t){return 8.+.06*std::exp(-std::pow((t-1./32.)/.005,2));};
 FIT
 assert(spandrelInvalidRejected==0);
 b0-=fit.lowerDrop;b1-=fit.lowerDrop;sealedTop0+=fit.upperLift;sealedTop1+=fit.upperLift;
 for(int i=0;i<=32;++i){double t=i/32.;assert(cathedral::roofWallContinuous(lowerAt(t),upperAt(t),3.,b0+(b1-b0)*t,sealedTop0+(sealedTop1-sealedTop0)*t));}
}
int main(){checkGeometry();}
'''
        for token, value in [('DOORS', doors), ('SUPPORT', support), ('OPENING', opening), ('FIT', fit)]:
            program = program.replace(token, value)
        compiler, environment = compiler_environment()
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            cpp = directory / 'probe.cpp'
            exe = directory / 'probe'
            cpp.write_text(program)
            includes = [ROOT / 'engine/src', ROOT / 'engine/include']
            if Path(compiler[0]).stem.lower() == 'cl':
                exe = exe.with_suffix('.exe')
                args = ['/nologo', '/std:c++20', '/EHsc', str(cpp), f'/Fe:{exe}'] + [f'/I{p}' for p in includes]
            else:
                args = ['-std=c++20', str(cpp), '-o', str(exe)] + [f'-I{p}' for p in includes]
            checked_run(compiler + args, cwd=directory, env=environment, timeout=45)
            checked_run([str(exe)], timeout=10)


if __name__ == '__main__':
    unittest.main()
