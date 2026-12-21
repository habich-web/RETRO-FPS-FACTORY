"""Compile the production cached-wall array routine against a recording GL stub."""
import pathlib
import shutil
import subprocess
import tempfile
import unittest

ROOT=pathlib.Path(__file__).resolve().parents[1]
SOURCE=(ROOT/'engine/src/sector_demo.cpp').read_text(encoding='utf-8')

class CachedWallArrays(unittest.TestCase):
    def test_vertex_layout_state_audits_and_counts(self):
        compiler=shutil.which('cl') or shutil.which('g++')
        if not compiler:
            self.skipTest('C++ compiler unavailable')
        actual=SOURCE[SOURCE.index('struct WallMeshVertex {'):SOURCE.index('using WallMeshKey=')] + \
               SOURCE[SOURCE.index('bool cachedWallArraysEnabled(){'):SOURCE.index('// END_CACHED_WALL_ARRAY_SUBMISSION')]
        prefix=r"""
#include <cassert>
#include <array>
#include <vector>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <limits>
#include <cstddef>
using std::size_t;
using GLsizei=int;
namespace sector { struct V {double x,y;}; }
enum {GL_CLIENT_VERTEX_ARRAY_BIT=1,GL_VERTEX_ARRAY=2,GL_TEXTURE_COORD_ARRAY=3,
      GL_COLOR_ARRAY=4,GL_DOUBLE=5,GL_FLOAT=6,GL_QUADS=7};
bool referenceDraw=false,architecture=true;
struct Audit {bool enabled=false;};
Audit trace,primitives;
Audit& architectureTrace(){return trace;}
Audit& primitiveAudit(){return primitives;}
int geometry=0,stencil=0;
int activeGeometryProbe(){return geometry;}
int surfaceOwnerProbe(){return stencil;}
bool submittingArchitecture(){return architecture;}
struct {std::uint64_t submissions=0,architecturalPrimitives=0;} frameRenderCounters;
struct Array {const unsigned char* ptr=nullptr; int stride=0;};
Array positions,uvs,colors;
int pushes=0,pops=0,enables=0,draws=0;
std::array<float,3> lastColor{};
std::array<double,2> lastUV{};
void glPushClientAttrib(int mode){assert(mode==GL_CLIENT_VERTEX_ARRAY_BIT);++pushes;}
void glPopClientAttrib(){++pops;}
void glEnableClientState(int mode){assert(mode>=GL_VERTEX_ARRAY&&mode<=GL_COLOR_ARRAY);++enables;}
void glVertexPointer(int count,int type,int stride,const void* ptr){assert(count==3&&type==GL_DOUBLE);positions={static_cast<const unsigned char*>(ptr),stride};}
void glTexCoordPointer(int count,int type,int stride,const void* ptr){assert(count==2&&type==GL_DOUBLE);uvs={static_cast<const unsigned char*>(ptr),stride};}
void glColorPointer(int count,int type,int stride,const void* ptr){assert(count==3&&type==GL_FLOAT);colors={static_cast<const unsigned char*>(ptr),stride};}
void glDrawArrays(int mode,int start,int count){
 assert(mode==GL_QUADS&&start==0&&(count==4||count==12));
 for(int i=0;i<count;++i){
  std::array<double,3> pos;std::memcpy(pos.data(),positions.ptr+i*positions.stride,sizeof pos);
  std::array<double,2> uv;std::memcpy(uv.data(),uvs.ptr+i*uvs.stride,sizeof uv);
  std::array<float,3> rgb;std::memcpy(rgb.data(),colors.ptr+i*colors.stride,sizeof rgb);
  assert(pos[0]==i+1.&&pos[1]==i+3.&&pos[2]==-(i+2.));
  assert(uv[0]==i+.25&&uv[1]==i+.5);
  assert(rgb[0]==float(i)*.125f&&rgb[1]==.5f&&rgb[2]==.75f);
 }
 ++draws;
}
void glColor3f(float r,float g,float b){lastColor={r,g,b};}
void glTexCoord2d(double u,double v){lastUV={u,v};}
"""
        suffix=r"""
int main(int argc,char**){
 std::vector<WallMeshVertex> mesh;
 for(int i=0;i<4;++i)mesh.emplace_back(sector::V{double(i+1),double(i+2)},i+3.,i+.25,i+.5,std::array<float,3>{float(i)*.125f,.5f,.75f});
 if(argc==1){assert(!trySubmitCachedWallArray(mesh)&&draws==0);return 0;}
 assert(trySubmitCachedWallArray(mesh));
 assert(draws==1&&pushes==1&&pops==1&&enables==3);
 assert(cachedWallArrayVertices==4);
 assert(frameRenderCounters.submissions==1&&frameRenderCounters.architecturalPrimitives==1&&cachedWallArrayBatches==1);
 assert(lastColor[0]==.375f&&lastUV[0]==3.25&&lastUV[1]==3.5);
 architecture=false;assert(trySubmitCachedWallArray(mesh));
 assert(frameRenderCounters.submissions==2&&frameRenderCounters.architecturalPrimitives==1);
 referenceDraw=true;assert(!trySubmitCachedWallArray(mesh));referenceDraw=false;
 trace.enabled=true;assert(!trySubmitCachedWallArray(mesh));trace.enabled=false;
 primitives.enabled=true;assert(!trySubmitCachedWallArray(mesh));primitives.enabled=false;
 geometry=1;assert(!trySubmitCachedWallArray(mesh));geometry=0;
 stencil=1;assert(!trySubmitCachedWallArray(mesh));stencil=0;
 assert(!trySubmitCachedWallArray({}));mesh.pop_back();assert(!trySubmitCachedWallArray(mesh));
 assert(draws==2&&pushes==2&&pops==2);
 assert(cachedWallArrayVertices==8);
 mesh.clear();
 for(int i=0;i<12;++i)mesh.emplace_back(sector::V{double(i+1),double(i+2)},i+3.,i+.25,i+.5,std::array<float,3>{float(i)*.125f,.5f,.75f});
 architecture=true;assert(trySubmitCachedWallArray(mesh));
 assert(draws==3&&pushes==3&&pops==3&&enables==9);
 assert(cachedWallArrayVertices==20&&cachedWallArrayBatches==3);
 assert(frameRenderCounters.submissions==3&&frameRenderCounters.architecturalPrimitives==4);
 assert(lastColor[0]==1.375f&&lastUV[0]==11.25&&lastUV[1]==11.5);
}
"""
        import os
        with tempfile.TemporaryDirectory() as d:
            root=pathlib.Path(d)
            cpp=root/'probe.cpp'; exe=root/'probe.exe'
            cpp.write_text(prefix+actual+suffix,encoding='utf-8')
            args=([compiler,'/nologo','/std:c++20','/EHsc',str(cpp),'/Fe:'+str(exe)]
                  if pathlib.Path(compiler).stem.lower()=='cl'
                  else [compiler,'-std=c++20',str(cpp),'-o',str(exe)])
            subprocess.run(args,cwd=root,check=True)
            subprocess.run([str(exe)],cwd=root,check=True,env={**os.environ,'RETRO_FPS_CACHED_WALL_ARRAYS':'0'})
            subprocess.run([str(exe),'enabled'],cwd=root,check=True,env={**os.environ,'RETRO_FPS_CACHED_WALL_ARRAYS':'1'})

    def test_live_integration_and_sweep_guard(self):
        self.assertIn('if(!trySubmitCachedWallArray(*cached))',SOURCE)
        self.assertIn('CACHED_WALL_ARRAY_SWEEP: batches=',SOURCE)
        sweep=(ROOT/'tools/cathedral_sweep.py').read_text(encoding='utf-8')
        self.assertIn('Experimental cached wall array path was not exercised',sweep)
        self.assertIn("event != 'baseline_capture'",sweep)

    def test_capture_vertex_evidence(self):
        import ast
        source=(ROOT/'tools/cathedral_sweep.py').read_text(encoding='utf-8')
        node=next(n for n in ast.parse(source).body
                  if isinstance(n,ast.FunctionDef) and n.name=='validate_wall_array_capture')
        namespace={}
        exec(compile(ast.Module(body=[node],type_ignores=[]),'<validator>','exec'),namespace)
        validate=namespace['validate_wall_array_capture']
        prefix=b'CACHED_WALL_ARRAY_SWEEP: batches=2\n'
        valid=b'CACHED_WALL_ARRAY_CAPTURE: frame=0 batches=2 vertices=8\n'
        validate(prefix+valid,[0])
        for bad in (b'',valid.replace(b'vertices=8',b'vertices=4'),
                    valid.replace(b'vertices=8',b'vertices=9'),
                    valid.replace(b'batches=2',b'batches=0'),
                    valid.replace(b'frame=0',b'frame=1'),valid+valid):
            with self.assertRaises(ValueError):
                validate(prefix+bad,[0])

if __name__=='__main__':
    unittest.main()
