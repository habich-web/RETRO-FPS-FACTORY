"""Replay the production canopy against a recording GL stub, without a GPU."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

SRC = Path(__file__).resolve().parents[1] / "engine" / "src"


class CanopyReplay(unittest.TestCase):
    def test_exact_stream_and_invalidation(self):
        compiler = shutil.which("g++") or shutil.which("clang++") or shutil.which("cl")
        if not compiler:
            self.skipTest("C++20 compiler unavailable")
        source = (SRC / "sector_demo.cpp").read_text(encoding="utf-8")

        def section(start, end):
            a = source.index(start)
            return source[a:source.index(end, a)]

        self.assertIn("staticCanopies.beginLevel(game.factorySeed,game.seed)", source)
        code = r"""
#include "cathedral_geometry.hpp"
#include "cathedral_lighting.hpp"
#include <bit>
#include <cassert>
#include <cstdint>
#include <unordered_map>
#include <utility>
namespace sector { struct V { double x,y; }; }
struct RoomLight { sector::V position; double height; float red,green,blue; };
std::vector<RoomLight> roomLights;
struct Audit {bool enabled=false;} trace, audit;
Audit& architectureTrace(){return trace;}
Audit& primitiveAudit(){return audit;}
bool referenceDraw=false, probe=false;
bool activeGeometryProbe(){return probe;}
bool surfaceOwnerProbe(){return false;}
std::array<float,3> color;
std::array<double,2> uv;
void glColor3f(float r,float g,float b){color={r,g,b};}
void glTexCoord2d(double u,double w){uv={u,w};}
constexpr int GL_QUADS=7;
bool drawing=false;
void auditedBegin(int mode){assert(!drawing&&mode==GL_QUADS);drawing=true;}
void auditedEnd(){assert(drawing);drawing=false;}
std::vector<std::array<double,8>> stream;
void v(sector::V p,double z){
 assert(drawing);
 stream.push_back({p.x,p.y,z,uv[0],uv[1],color[0],color[1],color[2]});
}
"""
        code += section("void litWallVertex(sector::V", "\n") + "\n"
        code += section("std::array<float,3> wallLightColor(", "// Every wall cell")
        code += section("struct WallMeshVertex {", "// v2.59.97: record")
        code += r"""
struct Room {double ceil=12,floor=0;} r;
double cx=2,cy=3,ex=6,ey=7;
auto draw(){
 stream.clear();
 const auto vault=cathedral::profile(r.ceil,r.floor);
 constexpr int segments=32;
"""
        code += section("// Cache only the fixed panel surface", "// v2.70: keep the cathedral masonry atlas")
        code += r"""
 assert(!drawing&&stream.size()==4096);
 return stream;
}
int main(){
 staticCanopies.beginLevel(1,2);
 roomLights.push_back({{2,3},10,.4f,.3f,.6f});
 auto compare=[](){
  referenceDraw=true;auto expected=draw();referenceDraw=false;
  assert(draw()==expected);assert(draw()==expected);
 };
 compare();
 assert(staticCanopies.builds==1&&staticCanopies.hits==1);
 roomLights[0].red=.9f;compare();
 cx+=.125;compare();ey+=.5;compare();r.ceil+=1;compare();r.floor+=.25;compare();
 assert(staticCanopies.builds==6&&staticCanopies.hits==6);
 for(bool* flag:{&probe,&trace.enabled,&audit.enabled}){
  *flag=true;draw();*flag=false;
 }
 assert(staticCanopies.hits==6);
 for(int i=0;i<34;i++){cy+=1;compare();}
 assert(staticCanopies.builds==32&&staticCanopies.vertices()<=32*4096);
 staticCanopies.beginLevel(1,3);
 assert(staticCanopies.vertices()==0&&staticCanopies.hits==0);compare();
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            src = Path(tmp) / "replay.cpp"
            exe = Path(tmp) / "replay.exe"
            src.write_text(code, encoding="utf-8")
            if Path(compiler).name.lower() in ("cl", "cl.exe"):
                args = ["/std:c++20", "/EHsc", "/I"+str(SRC), str(src), "/Fe:"+str(exe)]
            else:
                args = ["-std=c++20", "-O2", "-I", str(SRC), str(src), "-o", str(exe)]
            subprocess.run([compiler, *args], cwd=tmp, check=True)
            subprocess.run([str(exe)], cwd=tmp, check=True)


if __name__ == "__main__":
    unittest.main()
