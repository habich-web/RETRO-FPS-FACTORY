"""Compile the actual wall buffer cache against a deterministic GL test double.
Run from the repository root with Python 3 and a C++20 compiler.
"""
from pathlib import Path
import os
import subprocess
import tempfile

source = Path("engine/src/sector_demo.cpp").read_text(encoding="utf-8")
cache = source[source.index("constexpr std::size_t wallVboMaxBytes"):source.index("void reportWallVboCapability()")]
vertex = source[source.index("struct WallMeshVertex {"):source.index("WallMeshKey wallMeshKey(")]
prefix = r"""
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <map>
#include <unordered_map>
#include <vector>
#define APIENTRY
using GLuint=unsigned;using GLenum=unsigned;using GLint=int;using GLsizei=int;
namespace sector { struct V {double x,y;}; }
enum {GL_NO_ERROR,GL_CLIENT_VERTEX_ARRAY_BIT,GL_VERTEX_ARRAY,GL_COLOR_ARRAY,
 GL_TEXTURE_COORD_ARRAY,GL_DOUBLE,GL_FLOAT,GL_QUADS};
unsigned binding=17,generated=0,deleted=0,draws=0,error=0,depth=0;
bool missing=false,failUpload=false,failDraw=false;
void gen(int,unsigned* out){*out=++generated;}
void del(int,const unsigned*){++deleted;}
void bindBuffer(unsigned,unsigned n){binding=n;}
void data(unsigned,std::ptrdiff_t,const void*,unsigned){if(failUpload)error=1;}
using Proc=void(*)();
Proc SDL_GL_GetProcAddress(const char* name){
 if(missing)return nullptr;
 if(!strcmp(name,"glGenBuffers"))return Proc(gen);
 if(!strcmp(name,"glDeleteBuffers"))return Proc(del);
 if(!strcmp(name,"glBindBuffer"))return Proc(bindBuffer);
 if(!strcmp(name,"glBufferData"))return Proc(data);
 return nullptr;
}
unsigned glGetError(){auto e=error;error=0;return e;}
void glGetIntegerv(unsigned,int* n){*n=binding;}
void glPushClientAttrib(unsigned){++depth;}
void glPopClientAttrib(){--depth;}
void glEnableClientState(unsigned){}
void glVertexPointer(int,unsigned,int,const void*){}
void glTexCoordPointer(int,unsigned,int,const void*){}
void glColorPointer(int,unsigned,int,const void*){}
void glDrawArrays(unsigned,int,int count){assert(count==4&&binding==generated&&depth==1);++draws;if(failDraw)error=1;}
void glColor3f(float,float,float){}
void glTexCoord2d(double,double){}
bool referenceDraw=false,probe=false,owner=false;
struct Audit {bool enabled=false;} trace,audit;
Audit& architectureTrace(){return trace;}
Audit& primitiveAudit(){return audit;}
bool activeGeometryProbe(){return probe;}
bool surfaceOwnerProbe(){return owner;}
bool submittingArchitecture(){return true;}
struct {unsigned submissions=0,architecturalPrimitives=0;} frameRenderCounters;
"""
tests = r"""
int main(){
 assert(!canReserveWallVbo(0,0,0)&&!canReserveWallVbo(3,0,0));
 assert(!canReserveWallVbo(4,wallVboMaxBytes,0));
 assert(!canReserveWallVbo(4,0,wallVboMaxEntries));
 std::vector<WallMeshVertex> mesh(4);
 WallMeshKey key{1,2};
 WallBufferScope scope;
 wallBuffers.beginLevel(1,1);
 for(auto flag:{&referenceDraw,&probe,&owner,&trace.enabled,&audit.enabled}){
  *flag=true;assert(!trySubmitWallVbo(key,mesh));*flag=false;
 }
 assert(!generated&&!draws);
 assert(trySubmitWallVbo(key,mesh));
 wallBuffers.beginLevel(1,1);
 assert(trySubmitWallVbo(key,mesh));
 assert(generated==1&&wallBuffers.hits==1&&draws==2);
 assert(trySubmitWallVbo({1,3},mesh));
 assert(generated==2&&binding==17&&!depth);
 wallBuffers.beginLevel(1,2);
 assert(deleted==2&&wallBuffers.count()==0);
 missing=true;assert(!trySubmitWallVbo(key,mesh));missing=false;
 wallBuffers.beginLevel(2,2);
 failUpload=true;assert(!trySubmitWallVbo(key,mesh));failUpload=false;
 assert(deleted==3&&binding==17&&draws==3);
 assert(!trySubmitWallVbo(key,mesh)&&generated==3);
 wallBuffers.beginLevel(3,2);
 assert(trySubmitWallVbo(key,mesh));
 assert(frameRenderCounters.submissions==4&&frameRenderCounters.architecturalPrimitives==4);
 wallBuffers.releaseAll();assert(deleted==4&&binding==17&&!depth);
 // Repeated level regeneration must not accumulate live buffers.
 for(unsigned level=4;level<132;++level){
  wallBuffers.beginLevel(level,2);
  assert(trySubmitWallVbo(key,mesh));
  assert(wallBuffers.count()==1&&generated-deleted==1);
  wallBuffers.releaseAll();
  assert(wallBuffers.count()==0&&generated==deleted&&binding==17&&!depth);
  wallBuffers.releaseAll();
  assert(generated==deleted);
 }
 // Inject transient upload/draw failures while regenerating and retrying.
 // A failed draw must not count as a successful architectural submission.
 for(unsigned level=132;level<164;++level){
  wallBuffers.beginLevel(level,2);
  const auto submissionsBefore=frameRenderCounters.submissions;
  const auto primitivesBefore=frameRenderCounters.architecturalPrimitives;
  const auto fallbacksBefore=wallBuffers.fallbacks;
  const auto generatedBefore=generated;
  const bool uploadFailure=(level%2==0);
  failUpload=uploadFailure;failDraw=!uploadFailure;
  assert(!trySubmitWallVbo(key,mesh));
  failUpload=failDraw=false;
  assert(generated==generatedBefore+1);
  assert(wallBuffers.count()==(uploadFailure?0u:1u));
  assert(generated-deleted==wallBuffers.count());
  assert(binding==17&&!depth);
  assert(frameRenderCounters.submissions==submissionsBefore);
  assert(frameRenderCounters.architecturalPrimitives==primitivesBefore);
  const auto drawsAfterFailure=draws;
  // No repeated allocations or draws while this level is marked failed.
  assert(!trySubmitWallVbo(key,mesh));
  assert(generated==generatedBefore+1&&draws==drawsAfterFailure);
  assert(wallBuffers.fallbacks==fallbacksBefore+2);
  // Release while the simulated GL context is current, then retry same key.
  wallBuffers.releaseAll();
  assert(generated==deleted&&wallBuffers.count()==0&&binding==17&&!depth);
  assert(trySubmitWallVbo(key,mesh));
  assert(wallBuffers.count()==1&&frameRenderCounters.submissions==submissionsBefore+1);
  assert(frameRenderCounters.architecturalPrimitives==primitivesBefore+1);
  wallBuffers.releaseAll();
  assert(wallBuffers.count()==0&&generated==deleted&&binding==17&&!depth);
 }
}
"""
with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp) / "wall.cpp"
    path.write_text(prefix + vertex + cache + tests, encoding="utf-8")
    exe = path.with_suffix(".exe")
    subprocess.run([os.environ.get("CXX", "g++"), "-std=c++20", str(path), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True, env=dict(os.environ, RETRO_FPS_WALL_VBO="1"))
