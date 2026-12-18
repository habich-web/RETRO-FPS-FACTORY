import pathlib
import unittest

class SolidCacheContract(unittest.TestCase):
    def test_exact_map_invalidation_and_separate_epoch(self):
        source = (pathlib.Path(__file__).resolve().parents[1] / "engine/src/renderer.cpp").read_text()
        self.assertIn("solidGeometryRows!=w.rows", source)
        self.assertIn("solidGeometryRows=w.rows", source)
        self.assertIn("++solidGeometryEpoch==0", source)
        self.assertIn("solidGeometryReady[i]!=architecturalQueryCache.solidGeometryEpoch", source)
        self.assertIn("solidGeometryReady[i]=architecturalQueryCache.solidGeometryEpoch", source)
        self.assertNotIn("solidGeometryReady[i]!=architecturalQueryCache.frameEpoch", source)

    def test_runtime_cache_mutation(self):
        import shutil
        import subprocess
        import tempfile
        compiler = shutil.which("cl") or shutil.which("g++")
        if not compiler:
            self.skipTest("C++ compiler unavailable")
        source = (pathlib.Path(__file__).resolve().parents[1] / "engine/src/renderer.cpp").read_text()
        cache = source[source.index("struct ArchitecturalQueryCache {"):source.index("int spatialZone(")]
        prefix = r"""
#include <vector>
#include <string>
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstddef>
#include <cassert>
using std::size_t;
struct World {
 std::vector<std::string> rows;
 int width() const {return int(rows[0].size());}
 int height() const {return int(rows.size());}
};
struct ArchitectureBox {int value;};
int calls=0;
std::vector<ArchitectureBox> architectureSolids(const World& w,int x,int y){
 ++calls; return w.rows[y][x]=='#'?std::vector<ArchitectureBox>{{1}}:std::vector<ArchitectureBox>{};
}
void invalidateIndoorFootprintMask(){}
"""
        main = r"""
int main(){
 World w{{"..",".."}};
 {ArchitecturalFrameScope f(w);assert(cachedArchitectureSolids(w,0,0).empty());}
 {ArchitecturalFrameScope f(w);assert(cachedArchitectureSolids(w,0,0).empty());}
 assert(calls==1);
 w.rows[0][0]='#';
 {ArchitecturalFrameScope f(w);assert(cachedArchitectureSolids(w,0,0).size()==1);}
 assert(calls==2);
 w.rows[0][0]='.';
 {ArchitecturalFrameScope f(w);assert(cachedArchitectureSolids(w,0,0).empty());}
 assert(calls==3);
 World other{{"#"}};
 {ArchitecturalFrameScope f(other);assert(cachedArchitectureSolids(other,0,0).size()==1);}
 assert(calls==4);
}
"""
        with tempfile.TemporaryDirectory() as d:
            root = pathlib.Path(d)
            cpp = root / "probe.cpp"
            exe = root / "probe.exe"
            cpp.write_text(prefix + cache + main)
            args = [compiler, "/nologo", "/std:c++20", str(cpp), "/Fe:" + str(exe)] if pathlib.Path(compiler).stem.lower()=="cl" else [compiler, "-std=c++20", str(cpp), "-o", str(exe)]
            subprocess.run(args, cwd=d, check=True)
            subprocess.run([str(exe)], cwd=d, check=True)

if __name__ == "__main__":
    unittest.main()
