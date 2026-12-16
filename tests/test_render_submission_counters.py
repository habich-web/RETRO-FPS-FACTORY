"""Exercise the production counter wrappers with a fake GL backend."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "engine/src/sector_demo.cpp").read_text()

class RenderCounters(unittest.TestCase):
    @unittest.skipUnless(shutil.which("cl"), "MSVC environment required")
    def test_completed_frame_samples(self):
        # Compile the actual CSV aggregation path and feed two unequal windows.
        flush = SOURCE[SOURCE.index("auto flushFpsSample="):SOURCE.index("while(running){", SOURCE.index("auto flushFpsSample="))]
        harness = r"""
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <sstream>
#include <string>
using Uint64=std::uint64_t;
int main(){
 std::ostringstream fpsCsv;
 Uint64 fpsWindowStart=0;
 double fpsCounterHz=1000;
 unsigned fpsFrames=2,fpsSlow33=0,fpsSlow50=0;
 double fpsTotalMs=30,fpsMaxMs=20,fpsRenderTotalMs=10,fpsSwapTotalMs=6,fpsRenderMaxMs=7;
 std::uint64_t fpsSubmissions=12,fpsMaxSubmissions=8,fpsPrimitives=30,fpsMaxPrimitives=20;
""" + flush + r"""
 flushFpsSample(5000);
 assert(fpsCsv.str()=="5,2,0.4,15,20,0,0,5,3,7,6,8,15,20\n");
 assert(fpsFrames==0 && fpsSubmissions==0 && fpsPrimitives==0);
 const auto first=fpsCsv.str();
 flushFpsSample(5001);assert(fpsCsv.str()==first);
 fpsFrames=1;fpsTotalMs=10;fpsMaxMs=10;fpsRenderTotalMs=4;fpsRenderMaxMs=4;fpsSwapTotalMs=2;
 fpsSubmissions=3;fpsMaxSubmissions=3;fpsPrimitives=7;fpsMaxPrimitives=7;
 flushFpsSample(6000);
 assert(fpsCsv.str()==first+"1,1,1,10,10,0,0,4,2,4,3,3,7,7\n");
}
"""
        with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as folder:
            path = Path(folder)
            (path / "test.cpp").write_text(harness)
            subprocess.run(["cl", "/nologo", "/std:c++20", "/EHsc", "test.cpp", "/Fe:test.exe"], cwd=path, check=True, capture_output=True)
            subprocess.run([str(path / "test.exe")], check=True)

    def test_all_submission_paths_instrumented(self):
        self.assertEqual(SOURCE.count("glBegin("), 1)
        self.assertEqual(SOURCE.count("glEnd()"), 1)
        self.assertEqual(SOURCE.count("glVertex3d("), 1)
        self.assertIn("frameRenderCounters={};if(fpsBenchmark)", SOURCE)
        self.assertIn("average_gl_submissions,max_gl_submissions,average_architectural_primitives,max_architectural_primitives", SOURCE)

    @unittest.skipUnless(shutil.which("cl"), "MSVC environment required")
    def test_real_counter_wrappers(self):
        counters = SOURCE[SOURCE.index("struct FrameRenderCounters {"):SOURCE.index("// v2.59.175:")]
        harness = r"""
#include <cstdint>
#include <cassert>
using GLenum=unsigned; using GLdouble=double;
constexpr GLenum GL_QUADS=7,GL_TRIANGLES=4,GL_LINES=1;
bool architecture=false;
unsigned begins=0,ends=0,vertices=0;
void glBegin(GLenum){++begins;} void glEnd(){++ends;}
void glVertex3d(double,double,double){++vertices;}
""" + counters + r"""
bool submittingArchitecture(){return architecture || extraArchitecturalGeometry;}
int main(){
 countedBegin(GL_QUADS);for(int i=0;i<4;++i)countedVertex3d(0,0,0);countedEnd();
 assert(frameRenderCounters.submissions==1 && frameRenderCounters.architecturalPrimitives==0);
 architecture=true;
 countedBegin(GL_QUADS);for(int i=0;i<12;++i)countedVertex3d(0,0,0);countedEnd();
 countedBegin(GL_TRIANGLES);for(int i=0;i<6;++i)countedVertex3d(0,0,0);countedEnd();
 countedBegin(GL_LINES);for(int i=0;i<4;++i)countedVertex3d(0,0,0);countedEnd();
 assert(frameRenderCounters.submissions==4 && frameRenderCounters.architecturalPrimitives==5);
 assert(begins==4 && ends==4 && vertices==26);
 frameRenderCounters={};
 countedBegin(GL_TRIANGLES);countedVertex3d(0,0,0);countedEnd();
 countedBegin(GL_TRIANGLES);countedVertex3d(0,0,0);countedVertex3d(0,0,0);countedEnd();
 assert(frameRenderCounters.submissions==2 && frameRenderCounters.architecturalPrimitives==0);
 architecture=false;
 {ArchitecturalCounterScope outer;
  {ArchitecturalCounterScope nested;}
  assert(extraArchitecturalGeometry);
  countedBegin(GL_QUADS);for(int i=0;i<4;++i)countedVertex3d(0,0,0);countedEnd();
 }
 assert(!extraArchitecturalGeometry && frameRenderCounters.architecturalPrimitives==1);
}
"""
        with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as folder:
            path=Path(folder)
            (path/"test.cpp").write_text(harness)
            subprocess.run(["cl", "/nologo", "/std:c++20", "/EHsc", "test.cpp", "/Fe:test.exe"], cwd=path, check=True, capture_output=True)
            subprocess.run([str(path/"test.exe")], check=True)

