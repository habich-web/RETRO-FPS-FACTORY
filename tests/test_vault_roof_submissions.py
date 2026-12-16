"""Execute production vault emitters against a strict recording GL backend."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / 'engine/src/sector_demo.cpp').read_text()


class VaultSubmissions(unittest.TestCase):
    def test_diagnostic_state_stays_outside_batch(self):
        vault = SOURCE[SOURCE.index('   bool vaultBatchOpen=false;'):
                       SOURCE.index('   if(vaultTextured)glEnable(GL_TEXTURE_2D);')]
        for command in ('glEnable(', 'glDisable(', 'glBindTexture(',
                        'glDepthMask(', 'glPolygonMode(', 'glStencilFunc('):
            self.assertNotIn(command, vault)
        self.assertTrue(vault.rstrip().endswith('if(vaultBatchOpen)countedEnd();'))
        self.assertIn('sectorArchitectureDiagnostic=sectorArchitectureDiagnostic==1?0:1;', SOURCE)
        self.assertIn('sectorArchitectureDiagnostic=sectorArchitectureDiagnostic==2?0:2;', SOURCE)
        self.assertIn('if(sectorArchitectureDiagnostic==1){glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);}', SOURCE)
        self.assertIn('sectorSolidWallsVisible && sectorArchitectureDiagnostic!=2', SOURCE)

    def test_roof_state_and_audit_owner_stay_outside_batch(self):
        roof = SOURCE[SOURCE.index('  bool roofBatchOpen=false;'):
                      SOURCE.index('  // v2.59.322: Profile-following')]
        for command in ('glEnable(', 'glDisable(', 'glBindTexture(',
                        'glDepthMask(', 'glPolygonMode(', 'glStencilFunc(',
                        'PrimitivePassScope', 'PrimitiveRoomScope'):
            self.assertNotIn(command, roof)
        self.assertEqual(roof.count('auditedBegin('), 1)
        self.assertEqual(roof.count('auditedEnd()'), 1)
        self.assertIn('if(roofBatchOpen)auditedEnd();', roof)

    @unittest.skipUnless(shutil.which('cl'), 'MSVC environment required')
    def test_geometry_and_batch_boundaries(self):
        blocks = SOURCE[SOURCE.index('   bool vaultBatchOpen=false;'):
                        SOURCE.index('   // v2.247:')]
        roof = SOURCE[SOURCE.index('  bool roofBatchOpen=false;'):
                      SOURCE.index('  // v2.59.97:')]
        harness = r'''
#include "sector_world.hpp"
#include <array>
#include <cassert>
#include <cmath>
#include <limits>
#include <vector>
constexpr int GL_QUADS=7,GL_TRIANGLES=4;
bool open=false; int begins=0,ends=0,mode=0;
std::array<float,3> color{};
std::vector<std::array<double,6>> stream;
void countedBegin(int m){assert(!open);open=true;mode=m;++begins;}
void countedEnd(){assert(open);open=false;++ends;}
void auditedBegin(int m){countedBegin(m);}
void auditedEnd(){countedEnd();}
void glColor3f(float r,float g,float b){color={r,g,b};}
void countedVertex3d(double x,double y,double z){
 assert(open);stream.push_back({x,y,z,color[0],color[1],color[2]});
}
void run(bool separate){
''' + blocks + r'''
 const auto flush=[&](){if(vaultBatchOpen){countedEnd();vaultBatchOpen=false;}};
 assert(!vaultBlock({0,0},{0,0},0,1,.1));
 assert(!slopedVaultCourse({0,0},{1,0},0,1,.01,0));
 assert(!vaultBatchOpen);
 for(int i=0;i<12;++i){
  assert(vaultBlock({double(i),0},{double(i)+1,1},3,4,.1));
  if(separate)flush();
  assert(slopedVaultCourse({double(i),0},{double(i)+1,1},4,4.5,.1,i));
  if(separate)flush();
 }
 const double nan=std::numeric_limits<double>::quiet_NaN();
 assert(!vaultBlock({nan,0},{1,0},0,1,.1));
 assert(!slopedVaultCourse({0,0},{1,0},nan,1,.1,0));
 flush();
}
int main(){
 run(true);const auto expected=stream;assert(begins==24 && ends==24);
 stream.clear();begins=ends=0;run(false);
 assert(!open && begins==1 && ends==1 && stream==expected);
 stream.clear();begins=ends=0;
 unsigned acceptedRoofTriangles=0,rejectedRoofTriangles=0;
 auto roofTriangleValid=[](sector::V a,sector::V b,sector::V c){return sector::cross(b-a,c-a)>0;};
 auto vertex=[](sector::V p){countedVertex3d(p.x,p.y,0);};
''' + roof + r'''
 assert(!subdivide({0,0},{0,0},{0,0}));assert(begins==0);
 assert(subdivide({0,0},{6,0},{0,6}));
 assert(open && begins==1 && ends==0 && mode==GL_TRIANGLES);
 assert(stream.size()==108 && acceptedRoofTriangles==1 && rejectedRoofTriangles==1);
 size_t k=0;
 auto check=[&](int x,int y){assert(stream[k][0]==x && stream[k][1]==y);++k;};
 for(int i=0;i<6;++i)for(int j=0;j<6-i;++j){
  check(i,j);check(i+1,j);check(i,j+1);
  if(i+j+1<6){check(i+1,j);check(i+1,j+1);check(i,j+1);}
 }
 const auto first=stream;
 // Rejected ears between accepted ones neither close nor restart the batch.
 assert(!subdivide({0,0},{0,0},{0,0}));
 assert(subdivide({0,0},{6,0},{0,6}));
 assert(begins==1 && ends==0 && stream.size()==216);
 for(size_t i=0;i<first.size();++i)assert(stream[i+first.size()]==first[i]);
 if(roofBatchOpen)auditedEnd();
 assert(!open && begins==1 && ends==1);
 assert(acceptedRoofTriangles==2 && rejectedRoofTriangles==2);
}
'''
        with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as folder:
            path = Path(folder)
            (path / 'test.cpp').write_text(harness)
            subprocess.run(['cl', '/nologo', '/std:c++20', '/EHsc',
                            '/I' + str(ROOT / 'engine/include'), 'test.cpp', '/Fe:test.exe'],
                           cwd=path, check=True, capture_output=True)
            subprocess.run([str(path / 'test.exe')], check=True)


if __name__ == '__main__':
    unittest.main()
