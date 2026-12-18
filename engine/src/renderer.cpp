#include "cathedral_geometry.hpp"
#include "portal_stone_mesh.hpp"
#include <cstdint>
#include <array>
#include <limits>
#include "architecture_collision.hpp"
#include "architectural_visibility.hpp"
#include "renderer.hpp"
#include "procedural_lighting.hpp"
#include "combat.hpp"
#include <SDL3/SDL_opengl.h>
#include <SDL3/SDL.h>
#include <filesystem>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <cmath>
#include <algorithm>
#include <vector>
namespace {
int geometryProbeMode(){
 const char* mode=std::getenv("RETRO_FPS_GEOMETRY_PROBE");
 if(!mode)return 0;
 if(std::strcmp(mode,"walls")==0)return 1;
 if(std::strcmp(mode,"ceilings")==0)return 2;
 return 0;
}
constexpr double PI=3.141592653589793;
void vertex(double x,double h,double y){glVertex3d(x,h,-y);}
// v0.9.47: visible architecture. v0.9.46 put the decorative geometry *inside*
// solid wall voxels, behind the opaque wall faces, so the depth buffer hid it.
// These fixtures protrude into adjacent empty space without altering collision.
unsigned fixtureHash(int x,int y,int palette){
 unsigned v=static_cast<unsigned>(x)*73856093u ^ static_cast<unsigned>(y)*19349663u ^ static_cast<unsigned>(palette)*83492791u;
 v^=v>>16;v*=0x7feb352du;v^=v>>15;return v;
}
// v0.9.66: spatial zoning uses walkable geometry, not random per-surface rolls.
// 0 = circulation, 1 = room, 2 = service alcove, 3 = transition/threshold.
// v2.466: Frame-local memoization of repeated procedural architectural queries.
// The renderer invokes these for the same tiles from numerous drawing passes.
// Invalid tiles use the original uncached path; all entries are discarded per frame.
void invalidateIndoorFootprintMask();
struct ArchitecturalQueryCache {
 const World* world=nullptr;
 int width=0,height=0,palette=0;
 bool active=false, paletteReady=false;
 std::vector<int> zones, purposes, materials;
 std::vector<std::uint32_t> zoneReady, purposeReady, materialReady, wallZoneReady, lintelReady;
 std::uint32_t paletteEpoch=0;
 // Roof ownership and assembly eligibility are palette independent. Keep
 // negative results too: rejected overlapping assemblies are queried often.
 std::vector<int> dominantRoofs, drawnRoofs, wallMaterials;
 std::vector<std::uint32_t> dominantRoofReady, drawnRoofReady, wallMaterialReady;
 std::array<std::vector<signed char>,3> drawableRoofs;
 std::array<std::vector<std::uint32_t>,3> drawableRoofReady;
 // -1 unknown, 0 no lintel, 1 actual portal lintel. Shared by all wall passes.
 std::vector<signed char> portalLintels;
 // v2.468: lazy per-frame collision geometry cache; empty vectors are cached too.
 std::vector<std::vector<ArchitectureBox>> solidGeometry;
 std::vector<std::uint32_t> solidGeometryReady;
 std::vector<std::string> solidGeometryRows;
 std::uint32_t solidGeometryEpoch=0;
 std::vector<int> wallZones;
 // v2.473: shared integer-grid ceiling samples for flat and owned roofs.
 // The same vertex is sampled repeatedly by adjacent tiles and roof passes.
 std::vector<double> ceilingGridHeights;
 std::vector<std::uint32_t> ceilingGridReady;
 // v2.474: generation stamps avoid clearing two full tile grids every frame.
 std::uint32_t frameEpoch=0;
 void begin(const World& w){
  // This dependency must expire too, even if the frame stamp wraps around.
  invalidateIndoorFootprintMask();
  const bool dimensionsChanged=(width!=w.width()||height!=w.height());
  if(solidGeometryEpoch==0||dimensionsChanged||solidGeometryRows!=w.rows){
   solidGeometryRows=w.rows;
   if(++solidGeometryEpoch==0){
    std::fill(solidGeometryReady.begin(),solidGeometryReady.end(),0u);
    solidGeometryEpoch=1;
   }
  }
  world=&w;width=w.width();height=w.height();active=true;paletteReady=false;
  // Changing map dimensions must invalidate old slots even when epochs match.
  if(dimensionsChanged){
   std::fill(solidGeometryReady.begin(),solidGeometryReady.end(),0u);
   std::fill(ceilingGridReady.begin(),ceilingGridReady.end(),0u);
  }
  // v2.478: Palette-dependent entries must also expire each frame.
  // The previous implementation advanced paletteEpoch only when the palette
  // changed. On a stable palette, results from the previous world/frame could
  // be returned even after the map tiles were edited in place.
  // Increment once per frame and again on a palette switch within a frame.
  if(++paletteEpoch==0){
   std::fill(purposeReady.begin(),purposeReady.end(),0u);
   std::fill(materialReady.begin(),materialReady.end(),0u);
   std::fill(wallMaterialReady.begin(),wallMaterialReady.end(),0u);
   paletteEpoch=1;
  }
  if(++frameEpoch==0){
   std::fill(solidGeometryReady.begin(),solidGeometryReady.end(),0u);
   std::fill(ceilingGridReady.begin(),ceilingGridReady.end(),0u);
   std::fill(zoneReady.begin(),zoneReady.end(),0u);
   std::fill(wallZoneReady.begin(),wallZoneReady.end(),0u);
   std::fill(lintelReady.begin(),lintelReady.end(),0u);
   std::fill(dominantRoofReady.begin(),dominantRoofReady.end(),0u);
   std::fill(drawnRoofReady.begin(),drawnRoofReady.end(),0u);
   for(auto& ready:drawableRoofReady)std::fill(ready.begin(),ready.end(),0u);
   frameEpoch=1;
  }
  const size_t count=size_t(width)*size_t(height);
  zones.resize(count);purposes.resize(count);materials.resize(count);
  zoneReady.resize(count,0u);purposeReady.resize(count,0u);materialReady.resize(count,0u);
  portalLintels.resize(count);lintelReady.resize(count,0u);
  solidGeometry.resize(count);solidGeometryReady.resize(count,0u);
  wallZones.resize(count);wallZoneReady.resize(count,0u);
  dominantRoofs.resize(count);dominantRoofReady.resize(count,0u);
  drawnRoofs.resize(count);drawnRoofReady.resize(count,0u);
  wallMaterials.resize(count);wallMaterialReady.resize(count,0u);
  for(size_t i=0;i<drawableRoofs.size();++i){
   drawableRoofs[i].resize(count);drawableRoofReady[i].resize(count,0u);
  }
  const size_t gridCount=(size_t(width)+1)*(size_t(height)+1);
  ceilingGridHeights.resize(gridCount);
  ceilingGridReady.resize(gridCount,0u);
 }
 void end(){active=false;world=nullptr;}
 int index(const World& w,int x,int y) const {
  if(!active||world!=&w||x<0||y<0||x>=width||y>=height)return -1;
  return y*width+x;
 }
 void ensurePalette(int value){
  if(!paletteReady||palette!=value){
   palette=value;paletteReady=true;
   // Palette-specific values use a separate epoch: no per-tile clearing.
   if(++paletteEpoch==0){
    std::fill(purposeReady.begin(),purposeReady.end(),0u);
    std::fill(materialReady.begin(),materialReady.end(),0u);
    std::fill(wallMaterialReady.begin(),wallMaterialReady.end(),0u);
    paletteEpoch=1;
   }
  }
 }
};
ArchitecturalQueryCache architecturalQueryCache;
struct ArchitecturalFrameScope {
 explicit ArchitecturalFrameScope(const World& w){architecturalQueryCache.begin(w);}
 ~ArchitecturalFrameScope(){architecturalQueryCache.end();}
 ArchitecturalFrameScope(const ArchitecturalFrameScope&)=delete;
 ArchitecturalFrameScope& operator=(const ArchitecturalFrameScope&)=delete;
};
// Geometry is generated at most once per tile until map rows change. Returning a
// const reference avoids copying vectors in the portal and ceiling passes.
const std::vector<ArchitectureBox>& cachedArchitectureSolids(const World& w,int x,int y){
 const int idx=architecturalQueryCache.index(w,x,y);
 if(idx<0){
  // Valid rendering calls use in-bounds tiles while the frame scope is active.
  // Keep an isolated fallback for out-of-frame diagnostics.
  static thread_local std::vector<ArchitectureBox> fallback;
  fallback=architectureSolids(w,x,y);
  return fallback;
 }
 const size_t i=size_t(idx);
 if(architecturalQueryCache.solidGeometryReady[i]!=architecturalQueryCache.solidGeometryEpoch){
  architecturalQueryCache.solidGeometry[i]=architectureSolids(w,x,y);
  architecturalQueryCache.solidGeometryReady[i]=architecturalQueryCache.solidGeometryEpoch;
 }
 return architecturalQueryCache.solidGeometry[i];
}
int spatialZone(const World& w,int x,int y){
 const int cacheIndex=architecturalQueryCache.index(w,x,y);
 if(cacheIndex>=0&&architecturalQueryCache.zoneReady[size_t(cacheIndex)]==architecturalQueryCache.frameEpoch)
  return architecturalQueryCache.zones[size_t(cacheIndex)];
 const int result=[&](){
 if(w.solid(x,y))return 0;
 const bool west=!w.solid(x-1,y),east=!w.solid(x+1,y);
 const bool north=!w.solid(x,y-1),south=!w.solid(x,y+1);
 const int neighbors=int(west)+int(east)+int(north)+int(south);
 if(neighbors<=1)return 2;
 if(neighbors==2 && ((west&&east)||(north&&south)))return 0;
 if(neighbors>=3){
  int openness=0;
  for(int oy=-1;oy<=1;++oy)for(int ox=-1;ox<=1;++ox)
   if(!w.solid(x+ox,y+oy))++openness;
  return openness>=7?1:3;
 }
 return 3;
 }();
 if(cacheIndex>=0){architecturalQueryCache.zones[size_t(cacheIndex)]=result;architecturalQueryCache.zoneReady[size_t(cacheIndex)]=architecturalQueryCache.frameEpoch;}
 return result;
}
// v0.9.67: stable architectural districts and explicit room purposes.
// District identity is shared across neighboring cells, not rolled per face.
// Purpose: 0 circulation, 1 workshop, 2 storage, 3 command, 4 shrine,
// 5 reactor. Only broad walkable spaces receive functional room purposes.
int roomPurpose(const World& w,int x,int y,int palette){
 const int cacheIndex=architecturalQueryCache.index(w,x,y);
 if(cacheIndex>=0){
  architecturalQueryCache.ensurePalette(palette);
  const int cached=architecturalQueryCache.purposes[size_t(cacheIndex)];
  if(architecturalQueryCache.purposeReady[size_t(cacheIndex)]==architecturalQueryCache.paletteEpoch)return cached;
 }
 const int result=[&](){
 if(w.solid(x,y))return 0;
 const int zone=spatialZone(w,x,y);
 if(zone==0||zone==3)return 0;
 if(zone==2)return 2; // alcoves are always storage/service
 const int districtX=x>=0?x/7:(x-6)/7;
 const int districtY=y>=0?y/7:(y-6)/7;
 const unsigned h=fixtureHash(districtX,districtY,palette);
 return 1+int(h%5u);
 }();
 if(cacheIndex>=0){architecturalQueryCache.purposes[size_t(cacheIndex)]=result;architecturalQueryCache.purposeReady[size_t(cacheIndex)]=architecturalQueryCache.paletteEpoch;}
 return result;
}
int architecturalMaterial(const World& w,int x,int y,int palette){
 const int cacheIndex=architecturalQueryCache.index(w,x,y);
 if(cacheIndex>=0){
  architecturalQueryCache.ensurePalette(palette);
  const int cached=architecturalQueryCache.materials[size_t(cacheIndex)];
  if(architecturalQueryCache.materialReady[size_t(cacheIndex)]==architecturalQueryCache.paletteEpoch)return cached;
 }
 const int result=[&](){
 const int zone=spatialZone(w,x,y);
 if(zone==3)return 2; // durable threshold trim
 if(zone==0)return 0; // continuous corridor paving
 const int purpose=roomPurpose(w,x,y,palette);
 return purpose==2?1:purpose==3||purpose==5?2:purpose==4?1:0;
 }();
 if(cacheIndex>=0){architecturalQueryCache.materials[size_t(cacheIndex)]=result;architecturalQueryCache.materialReady[size_t(cacheIndex)]=architecturalQueryCache.paletteEpoch;}
 return result;
}
// Material on a wall is determined by its adjacent room, not wall-cell noise.
int architecturalWallMaterial(const World& w,int x,int y,int palette){
 const int cacheIndex=architecturalQueryCache.index(w,x,y);
 if(cacheIndex>=0){
  architecturalQueryCache.ensurePalette(palette);
  if(architecturalQueryCache.wallMaterialReady[size_t(cacheIndex)]==architecturalQueryCache.paletteEpoch)
   return architecturalQueryCache.wallMaterials[size_t(cacheIndex)];
 }
 int chosen=0,bestZone=-1;
 for(int f=0;f<4;++f){
  const int nx=x+(f==0?-1:f==1?1:0);
  const int ny=y+(f==2?-1:f==3?1:0);
  if(w.solid(nx,ny))continue;
  const int z=spatialZone(w,nx,ny);
  if(z>bestZone){bestZone=z;chosen=architecturalMaterial(w,nx,ny,palette);}
 }
 if(cacheIndex>=0){
  architecturalQueryCache.wallMaterials[size_t(cacheIndex)]=chosen;
  architecturalQueryCache.wallMaterialReady[size_t(cacheIndex)]=architecturalQueryCache.paletteEpoch;
 }
 return chosen;
}
int wallZone(const World& w,int x,int y){
 const int cacheIndex=architecturalQueryCache.index(w,x,y);
 if(cacheIndex>=0){
  const int cached=architecturalQueryCache.wallZones[size_t(cacheIndex)];
  if(architecturalQueryCache.wallZoneReady[size_t(cacheIndex)]==architecturalQueryCache.frameEpoch)return cached;
 }
 // Only actual exposed faces count. An isolated service alcove can receive
 // a terminal, while corridor walls retain structural trim only.
 int zone=0;
 for(int face=0;face<4;++face){
  const int nx=x+(face==0?-1:face==1?1:0);
  const int ny=y+(face==2?-1:face==3?1:0);
  if(!w.solid(nx,ny))zone=std::max(zone,spatialZone(w,nx,ny));
 }
 if(cacheIndex>=0){architecturalQueryCache.wallZones[size_t(cacheIndex)]=zone;architecturalQueryCache.wallZoneReady[size_t(cacheIndex)]=architecturalQueryCache.frameEpoch;}
 return zone;
}
extern GLuint architecturalTextures[3];
// Emit an untextured cuboid into an already-open GL_QUADS batch.
// Color changes are legal inside glBegin/glEnd, allowing the vaulted roof
// to retain its per-rib lighting without 91 separate draw submissions.
void emitArchitecturalBox(double x0,double y0,double z0,double x1,double y1,double z1){
 vertex(x0,y0,z0);vertex(x1,y0,z0);vertex(x1,y1,z0);vertex(x0,y1,z0);
 vertex(x1,y0,z1);vertex(x0,y0,z1);vertex(x0,y1,z1);vertex(x1,y1,z1);
 vertex(x0,y0,z1);vertex(x0,y0,z0);vertex(x0,y1,z0);vertex(x0,y1,z1);
 vertex(x1,y0,z0);vertex(x1,y0,z1);vertex(x1,y1,z1);vertex(x1,y1,z0);
 vertex(x0,y1,z0);vertex(x1,y1,z0);vertex(x1,y1,z1);vertex(x0,y1,z1);
 vertex(x0,y0,z1);vertex(x1,y0,z1);vertex(x1,y0,z0);vertex(x0,y0,z0);
}
void architecturalBox(double x0,double y0,double z0,double x1,double y1,double z1){
 glBegin(GL_QUADS);
 emitArchitecturalBox(x0,y0,z0,x1,y1,z1);
 glEnd();
}
// Normal points from a wall cell toward its exposed traversable neighbor.
// UV-mapped architectural cuboids. The original untextured wallMountedBox
// produced flat cyan screens, yellow jambs and featureless columns.
void emitArchitecturalTexturedBox(double x0,double y0,double z0,double x1,double y1,double z1){
 auto q=[](double a,double b,double c,double d,double e,double f,double g,double h,double i,double j,double k,double l){
  glTexCoord2f(0,0);vertex(a,b,c);glTexCoord2f(1,0);vertex(d,e,f);
  glTexCoord2f(1,1);vertex(g,h,i);glTexCoord2f(0,1);vertex(j,k,l);
 };
 q(x0,y0,z0,x1,y0,z0,x1,y1,z0,x0,y1,z0);
 q(x1,y0,z1,x0,y0,z1,x0,y1,z1,x1,y1,z1);
 q(x0,y0,z1,x0,y0,z0,x0,y1,z0,x0,y1,z1);
 q(x1,y0,z0,x1,y0,z1,x1,y1,z1,x1,y1,z0);
 q(x0,y1,z0,x1,y1,z0,x1,y1,z1,x0,y1,z1);
 q(x0,y0,z1,x1,y0,z1,x1,y0,z0,x0,y0,z0);
}
// v2.451: batch consecutive portal solids into one immediate-mode draw.
// Keep all 24 vertices and UVs identical to the legacy cuboid renderer.
void architecturalTexturedBox(double x0,double y0,double z0,double x1,double y1,double z1){
 glEnable(GL_TEXTURE_2D);
 glBegin(GL_QUADS);
 emitArchitecturalTexturedBox(x0,y0,z0,x1,y1,z1);
 glEnd();
}
// v0.9.79: partial-height wall sectors. Window cells remain collision-solid,
// but the wall is built from sill, lintel and jamb meshes; no opaque face
// covers the aperture. All exposed surfaces use UV-mapped material textures.
// Geometry-layer portal trim: traversable thresholds get an overhead lintel
// and paired shallow jambs. Their aperture remains completely walkable.
// v2.429: closed 3-D sloping ashlar band. The former portal hood was a
// single zero-thickness quad, which disappeared edge-on and could flicker
// against its own lintel. This solid has two faces and four sealed edges.
void gothicPortalAshlar(double u0,double h0,double u1,double h1,
                        double depth0,double depth1,double halfBand,
                        bool alongX,bool batchOpen=false){
 const double du=u1-u0,dh=h1-h0;
 const double length=std::sqrt(du*du+dh*dh);
 if(length<1e-8)return;
 const double nu=-dh/length*halfBand,nh=du/length*halfBand;
 auto emit=[&](double u,double h,double d){
  glTexCoord2d(u,h);
  if(alongX)vertex(u,h,d);else vertex(d,h,u);
 };
 if(!batchOpen)glBegin(GL_QUADS);
 for(int face=0;face<2;++face){
  const double d=face?depth1:depth0;
  emit(u0+nu,h0+nh,d);emit(u1+nu,h1+nh,d);
  emit(u1-nu,h1-nh,d);emit(u0-nu,h0-nh,d);
 }
 const double a[4][2]={{u0+nu,h0+nh},{u1+nu,h1+nh},
                        {u1-nu,h1-nh},{u0-nu,h0-nh}};
 for(int i=0;i<4;++i){
  const int j=(i+1)%4;
  emit(a[i][0],a[i][1],depth0);emit(a[j][0],a[j][1],depth0);
  emit(a[j][0],a[j][1],depth1);emit(a[i][0],a[i][1],depth1);
 }
 if(!batchOpen)glEnd();
}
// v2.430: a solid triangular spandrel, tied to the *shared portal lintel*.
// The lower diagonal is the visible pointed Gothic aperture boundary.
// Its lowest point is above player height; no collision footprint changes.
void portalSpandrel(double edge,double crown,double zSpring,double zTop,
                    double d0,double d1,bool alongX){
 auto v=[&](double u,double h,double d){
  glTexCoord2d(u*2.,h*2.);
  if(alongX)vertex(u,h,d);else vertex(d,h,u);
 };
 glBegin(GL_TRIANGLES);
 if(edge<crown){
  v(edge,zSpring,d0);v(edge,zTop,d0);v(crown,zTop,d0);
  v(crown,zTop,d1);v(edge,zTop,d1);v(edge,zSpring,d1);
 }else{
  v(crown,zTop,d0);v(edge,zTop,d0);v(edge,zSpring,d0);
  v(edge,zSpring,d1);v(edge,zTop,d1);v(crown,zTop,d1);
 }
 glEnd();
 glBegin(GL_QUADS);
 v(edge,zSpring,d0);v(edge,zSpring,d1);v(edge,zTop,d1);v(edge,zTop,d0);
 v(edge,zTop,d0);v(edge,zTop,d1);v(crown,zTop,d1);v(crown,zTop,d0);
 v(crown,zTop,d0);v(crown,zTop,d1);v(edge,zSpring,d1);v(edge,zSpring,d0);
 glEnd();
}
// v2.431: tapered, closed voussoir prisms follow the true opening edge.
// Unlike an axis-aligned box, the lower and upper boundaries stay parallel
// to the diagonal stone reveal, so no rectangular teeth cross the aperture.
// v2.435: a true slope-normal masonry band. Previous arch stones were
// extruded vertically, giving them different apparent thickness depending
// on the arch slope and leaving uneven joints near the keystone.
void portalVoussoir(double u0,double u1,double h0,double h1,
                    double d0,double d1,double thickness,bool alongX,bool batchOpen=false){
 std::array<cathedral::PortalStoneVertex,24> mesh;
 if(!cathedral::portalStoneMesh(u0,u1,h0,h1,d0,d1,thickness,mesh))return;
 if(!batchOpen)glBegin(GL_QUADS);
 for(const auto& p:mesh){
  glTexCoord2d(p.s,p.t);
  if(alongX)vertex(p.u,p.h,p.d);else vertex(p.d,p.h,p.u);
 }
 if(!batchOpen)glEnd();
}
// v2.438: monumental *wide* room transition. The existing portal renderer
// only ever handles one-tile corridors. Three-tile room openings previously
// had no dedicated architectural composition and stayed visibly rectangular.
// This assembly is render-only and occupies the upper 9% of the opening;
// the floor and full human-height passage remain clear.
void drawWideRoomTransition(const World& w,int x,int y){
 const auto opening=findWideRoomTransition(w,x,y);
 if(!opening.valid)return;
 const GLboolean textureWasEnabled=glIsEnabled(GL_TEXTURE_2D);
 GLint previousTexture=0;glGetIntegerv(GL_TEXTURE_BINDING_2D,&previousTexture);
 glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,architecturalTextures[0]);
 // v2.483: Batch the wide transition's opaque textured masonry into one
 // OpenGL submission instead of opening/closing GL_QUADS for each block.
 // Keep individual per-stone colors, coordinates and UVs unchanged.
 struct MasonryBox { double x0,y0,z0,x1,y1,z1; float r,g,b; };
 static thread_local std::vector<MasonryBox> masonry;
 masonry.clear();
 if(masonry.capacity()<96)masonry.reserve(96);
 float masonryR=1.f,masonryG=1.f,masonryB=1.f;
 auto masonryColor=[&](float r,float g,float b){
  masonryR=r;masonryG=g;masonryB=b;
  glColor3f(r,g,b); // non-box portal pieces retain their original tint
 };
 auto masonryBox=[&](double x0,double y0,double z0,double x1,double y1,double z1){
  masonry.push_back({x0,y0,z0,x1,y1,z1,masonryR,masonryG,masonryB});
 };
 const bool alongX=opening.alongX;
 const double start=alongX?x-1.:y-1.;
 const double end=alongX?x+2.:y+2.;
 const double depth0=alongX?y+.41:x+.41;
 const double depth1=alongX?y+.59:x+.59;
 const double middle=(start+end)*.5;
 // v2.439: massive engaged piers tie the span back to its REAL wall
 // shoulders. Both faces get plinths, tall shafts and abacus capitals.
 // All details stay on solid shoulder tiles, never in the 3-tile opening.
 for(int side=0;side<2;++side){
  const double u=side==0?start-.24:end+.24;
  for(int face=0;face<2;++face){
   const double d=face==0?depth0-.055:depth1+.055;
   masonryColor(.45f,.47f,.52f);
   if(alongX)masonryBox(u-.15,.015,d-.045,u+.15,.11,d+.045);
   else masonryBox(d-.045,.015,u-.15,d+.045,.11,u+.15);
   masonryColor(.58f,.59f,.62f);
   if(alongX)masonryBox(u-.10,.11,d-.030,u+.10,.82,d+.030);
   else masonryBox(d-.030,.11,u-.10,d+.030,.82,u+.10);
   masonryColor(.70f,.67f,.59f);
   if(alongX)masonryBox(u-.17,.82,d-.050,u+.17,.915,d+.050);
   else masonryBox(d-.050,.82,u-.17,d+.050,.915,u+.17);
  }
 }
 // v2.441: shoulder-to-arch structural composition. These wall-facing
 // buttresses belong to the SOLID shoulder cells, not the open threshold.
 // Each side has a foot, tapered shaft, abacus and paired return ribs.
 // The shallow cross-section keeps them out of the center passage.
 for(int side=0;side<2;++side){
  const double u=side==0?start-.30:end+.30;
  for(int face=0;face<2;++face){
   const double d=face==0?depth0-.085:depth1+.085;
   masonryColor(.35f,.37f,.41f);
   if(alongX)masonryBox(u-.21,.008,d-.07,u+.21,.075,d+.07);
   else masonryBox(d-.07,.008,u-.21,d+.07,.075,u+.21);
   // Three shaft sections give each support a readable masonry rhythm.
   for(int section=0;section<3;++section){
    const double z0=.075+section*.235,z1=z0+.235;
    const float tone=section==1?.57f:.49f;
    masonryColor(tone,tone*.99f,tone*.95f);
    const double half=.145-.013*section;
    if(alongX)masonryBox(u-half,z0,d-.047,u+half,z1,d+.047);
    else masonryBox(d-.047,z0,u-half,d+.047,z1,u+half);
    // Narrow horizontal ashlar joint: drawn on the shaft's exposed face.
    masonryColor(.36f,.37f,.39f);
    if(alongX)masonryBox(u-half-.004,z1-.008,d-.052,
                                       u+half+.004,z1+.003,d+.052);
    else masonryBox(d-.052,z1-.008,u-half-.004,
                                  d+.052,z1+.003,u+half+.004);
   }
   masonryColor(.71f,.67f,.59f);
   if(alongX)masonryBox(u-.19,.78,d-.065,u+.19,.86,d+.065);
   else masonryBox(d-.065,.78,u-.19,d+.065,.86,u+.19);
  }
 }
 // Longitudinal springer courses follow the full opening depth, joining
 // both portal faces into one stone assembly rather than floating ornaments.
 for(int side=0;side<2;++side){
  const double u=side==0?start:end;
  masonryColor(.65f,.62f,.55f);
  if(alongX)masonryBox(u-.10,.785,depth0-.065,
                                     u+.10,.825,depth1+.065);
  else masonryBox(depth0-.065,.785,u-.10,
                                depth1+.065,.825,u+.10);
 }
 // v2.442: return-wall masonry ties the arch's two face elevations
 // into the adjacent solid shoulder cells. Previous decorative piers sat
 // on separate face planes, making the opening read like a freestanding
 // frame. These short transverse courses physically bridge the two faces.
 // The courses remain outside the three-cell open span; all coordinates
 // are derived from the same shoulder boundaries as the wide arch.
 for(int side=0;side<2;++side){
  const double u=side==0?start-.31:end+.31;
  for(int course=0;course<5;++course){
   const double z0=.14+course*.142;
   const double z1=z0+.027;
   const double width=.19-.011*course;
   const float tint=course%2?.55f:.66f;
   masonryColor(tint,tint*.97f,tint*.91f);
   if(alongX)masonryBox(u-width,z0,depth0-.14,
                                      u+width,z1,depth1+.14);
   else masonryBox(depth0-.14,z0,u-width,
                                 depth1+.14,z1,u+width);
  }
  // A single shoulder abacus bridges both face capitals directly beneath
  // the overhead arch. It never spans the central opening.
  masonryColor(.72f,.68f,.60f);
  if(alongX)masonryBox(u-.23,.84,depth0-.15,
                                     u+.23,.885,depth1+.15);
  else masonryBox(depth0-.15,.84,u-.23,
                                depth1+.15,.885,u+.23);
 }
 // v2.443: connect the three-cell transition to the adjoining vault
 // with full-depth stone ribs and stepped transverse corbels. Previous
 // arch profiles stopped at the threshold plane and looked disconnected
 // from the ceiling when seen obliquely. The ribs extend into both rooms,
 // but remain in the upper 10% of the one-unit-tall sector.
 glBegin(GL_QUADS);
 for(int face=0;face<2;++face){
  const double d=face==0?depth0-.24:depth1+.24;
  for(int side=0;side<2;++side){
   const double edge=side==0?start:end;
   const double inner=edge+(middle-edge)*.38;
   // Three voussoirs bridge the solid wall shoulder into the vault rib.
   for(int course=0;course<3;++course){
    const double t0=double(course)/3.,t1=double(course+1)/3.;
    const double u0=edge+(inner-edge)*t0;
    const double u1=edge+(inner-edge)*t1;
    const double z0=.865+.072*t0,z1=.865+.072*t1;
    const float tone=course==1?.60f:.69f;
    masonryColor(tone,tone*.95f,tone*.87f);
    portalVoussoir(u0,u1,z0,z1,d-.055,d+.055,.024,alongX,true);
   }
  }
 }
 glEnd();
 // The central ceiling spine runs through the threshold and projects
 // beyond its faces, providing a continuous visual load path to the vault.
 masonryColor(.66f,.64f,.60f);
 if(alongX){
  masonryBox(middle-.047,.951,depth0-.28,
                           middle+.047,.992,depth1+.28);
  masonryBox(start-.055,.947,depth0-.24,
                           start+.055,.986,depth1+.24);
  masonryBox(end-.055,.947,depth0-.24,
                           end+.055,.986,depth1+.24);
 }else{
  masonryBox(depth0-.28,.951,middle-.047,
                           depth1+.28,.992,middle+.047);
  masonryBox(depth0-.24,.947,start-.055,
                           depth1+.24,.986,start+.055);
  masonryBox(depth0-.24,.947,end-.055,
                           depth1+.24,.986,end+.055);
 }
 // v2.496: structural ceiling-to-portal ties.  Each side of the wide
 // opening gets a shallow transverse collar that connects the entrance
 // shoulder to the ceiling behind BOTH portal faces.  All material stays
 // above 0.94 units, outside the walkable doorway.  Unlike an opaque
 // horizontal doorway slab these narrow ties run with the ceiling and
 // retain the complete central opening below the pointed arch.
 for(int side=0;side<2;++side){
  const double u=side==0?start+.095:end-.095;
  masonryColor(.57f,.56f,.53f);
  if(alongX)masonryBox(u-.055,.945,depth0-.40,u+.055,.990,depth1+.40);
  else masonryBox(depth0-.40,.945,u-.055,depth1+.40,.990,u+.055);
  // Twin short corbels establish a visible connection from each face
  // to the vault springing, without blocking the opening at eye height.
  for(int face=0;face<2;++face){
   const double d=face==0?depth0-.18:depth1+.18;
   masonryColor(.66f,.63f,.58f);
   if(alongX)masonryBox(u-.085,.921,d-.095,u+.085,.953,d+.095);
   else masonryBox(d-.095,.921,u-.085,d+.095,.953,u+.085);
  }
 }
 // Continuous load-bearing lintel, with two stepped stringcourses.
 masonryColor(.47f,.48f,.53f);
 if(alongX)masonryBox(start,.925,depth0,end,.985,depth1);
 else masonryBox(depth0,.925,start,depth1,.985,end);
 for(int band=0;band<2;++band){
  const double z=.916+band*.067;
  masonryColor(band?.67f:.56f,band?.64f:.55f,band?.59f:.53f);
  if(alongX)masonryBox(start-.06,z,depth0-.035,end+.06,z+.014,depth1+.035);
  else masonryBox(depth0-.035,z,start-.06,depth1+.035,z+.014,end+.06);
 }
 // v2.440: replace the nearly horizontal 3.5cm arch with a real
 // 12.5cm pointed profile. The lowest masonry remains above .80 units;
 // keep collision unchanged until Windows clearance is verified.
 masonryColor(.57f,.55f,.51f);
 portalSpandrel(start,middle,.80,.925,depth0,depth1,alongX);
 portalSpandrel(end,middle,.80,.925,depth0,depth1,alongX);
 masonryColor(.78f,.72f,.61f);
 if(alongX)masonryBox(middle-.075,.908,depth0-.02,middle+.075,.965,depth1+.02);
 else masonryBox(depth0-.02,.908,middle-.075,depth1+.02,.965,middle+.075);
 // v2.440: diagonal ribs follow the pointed opening rather than
 // spanning it with an opaque horizontal stripe. They are thin
 // face-mounted relief and leave the central walkable span clear.
 glBegin(GL_QUADS);
 for(int face=0;face<2;++face){
  const double d=face==0?depth0-.028:depth1+.028;
  for(int side=0;side<2;++side){
   const double edge=side?end:start;
   masonryColor(.74f,.69f,.61f);
   portalVoussoir(edge,middle,.80,.925,d-.016,d+.016,.012,alongX,true);
  }
 }
 // Three large voussoir-like relief blocks on each side, not dozens of
 // detached thin decorative strips.
 for(int side=0;side<2;++side){
  const double edge=side?end:start;
  for(int i=0;i<3;++i){
   const double t0=i/3.,t1=(i+1)/3.;
   const double u0=edge+(middle-edge)*t0,u1=edge+(middle-edge)*t1;
   const double z0=.80+.125*t0,z1=.80+.125*t1;
   masonryColor(i%2?.60f:.68f,i%2?.58f:.65f,i%2?.56f:.61f);
   portalVoussoir(u0,u1,z0,z1,depth0-.015,depth1+.015,.012,alongX,true);
  }
 }
 glEnd();
 // One GL_QUADS batch for all opaque textured cuboids in this portal.
 // OpenGL's depth buffer resolves their intersections with the arch prisms.
 if(!masonry.empty()){
  glBegin(GL_QUADS);
  for(const auto& box:masonry){
   glColor3f(box.r,box.g,box.b);
   emitArchitecturalTexturedBox(box.x0,box.y0,box.z0,box.x1,box.y1,box.z1);
  }
  glEnd();
  glColor3f(masonryR,masonryG,masonryB);
 }
 glBindTexture(GL_TEXTURE_2D,previousTexture);
 if(!textureWasEnabled)glDisable(GL_TEXTURE_2D);
}
void drawDoorPortal(const World& w,int x,int y){
 const auto& solids=cachedArchitectureSolids(w,x,y);
 if(solids.empty())return;
 const GLboolean textureWasEnabled=glIsEnabled(GL_TEXTURE_2D);
 GLint previousTexture=0;glGetIntegerv(GL_TEXTURE_BINDING_2D,&previousTexture);
 glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,architecturalTextures[0]);
 glColor3f(.68f,.68f,.62f);
 // v2.451: the original loop submitted six quads per solid using one
 // glBegin/glEnd pair *per box*. The same quads now share one batch.
 glBegin(GL_QUADS);
 for(const auto& b:solids)emitArchitecturalTexturedBox(b.x0,b.z0,b.y0,b.x1,b.z1,b.y1);
 glEnd();
 // v2.430: real pointed silhouettes at actual walkable portals.
 // Earlier upgrades changed only face-mounted decoration while the opening
 // remained rectangular. Anchor paired stone wedges to the lintel in the
 // same architectureSolids collection used for rendering and collision.
 // This is overhead visual masonry only: .76 is above the passage's normal
 // traversable body volume, while the shared lintel still begins at .88.
 const auto portal=findPortalAssembly(w,x,y);
 if(portal.valid){
  // v2.488: submit the repeated jamb, masonry-course and cornice cuboids
  // in a single texture-consistent batch. Curved arch prisms still render
  // immediately; the depth buffer resolves their opaque intersections.
  struct PortalStone { double x0,y0,z0,x1,y1,z1; float r,g,b; };
  static thread_local std::vector<PortalStone> portalStones;
  portalStones.clear();
  if(portalStones.capacity()<64)portalStones.reserve(64);
  float stoneR=.68f,stoneG=.68f,stoneB=.62f;
  auto portalColor=[&](float r,float g,float b){
   stoneR=r;stoneG=g;stoneB=b;
   glColor3f(r,g,b); // arch triangles use the current OpenGL color
  };
  auto portalBox=[&](double x0,double y0,double z0,double x1,double y1,double z1){
   portalStones.push_back({x0,y0,z0,x1,y1,z1,stoneR,stoneG,stoneB});
  };
  const auto& b=portal.lintel;
  const double sx=b.x1-b.x0,sy=b.y1-b.y0;
  const bool alongX=sx>.90 && sy>.18 && sy<.30;
  const bool alongY=sy>.90 && sx>.18 && sx<.30;
  const double start=alongX?b.x0:b.y0;
  const double end=alongX?b.x1:b.y1;
  const double middle=(start+end)*.5;
  const double depth0=alongX?b.y0:b.x0;
  const double depth1=alongX?b.y1:b.x1;
  portalColor(.58f,.56f,.53f);
  portalSpandrel(start,middle,.76,b.z0,depth0,depth1,alongX);
  portalSpandrel(end,middle,.76,b.z0,depth0,depth1,alongX);
  // Twelve individually jointed, slope-matched voussoirs per flank.
  // The stones sit INSIDE the existing upper masonry interval and have
  // full doorway depth, so the arch is legible from either room.
  constexpr int kVoussoirs=12;
  // All flank stones share texture and primitive state.
  glBegin(GL_QUADS);
  for(int side=0;side<2;++side){
   const double edge=side==0?start:end;
   for(int j=0;j<kVoussoirs;++j){
    const double t0=double(j)/kVoussoirs;
    const double t1=double(j+1)/kVoussoirs;
    const double u0=edge+(middle-edge)*t0;
    const double u1=edge+(middle-edge)*t1;
    const double h0=.76+(b.z0-.76)*t0;
    const double h1=.76+(b.z0-.76)*t1;
    const float mortar=(j%3==0)? .74f:.87f;
    portalColor(.72f*mortar,.68f*mortar,.61f*mortar);
    portalVoussoir(u0,u1,h0,h1,depth0-.008,depth1+.008,.020,alongX,true);
   }
  }
  glEnd();
  // Two stepped impost stones terminate the arch on its real jambs.
  // They are intentionally thin, face-visible masonry rather than
  // new solid collision obstacles in the passage.
  portalColor(.64f,.61f,.55f);
  if(alongX){
   portalBox(start-.012,.760,depth0-.015,start+.08,.790,depth1+.015);
   portalBox(end-.08,.760,depth0-.015,end+.012,.790,depth1+.015);
  }else{
   portalBox(depth0-.015,.760,start-.012,depth1+.015,.790,start+.08);
   portalBox(depth0-.015,.760,end-.08,depth1+.015,.790,end+.012);
  }
  // v2.437: portal-to-wall transition. The old frame ended abruptly at
  // the doorway tile and read as an isolated rectangle. These paired
  // engaged shafts, alternating stone courses, recessed reveal panels and
  // lintel crown bands attach to the ACTUAL verified jamb/lintel footprint.
  // Every shaft remains in the existing jamb horizontal footprint; the
  // center of the walkable aperture receives no new vertical obstacles.
  for(int flank=0;flank<2;++flank){
   const double jamb0=flank==0?start:end-.08;
   const double jamb1=flank==0?start+.08:end;
   const double shaft0=jamb0+.010,shaft1=jamb1-.010;
   portalColor(.45f,.46f,.49f);
   if(alongX)portalBox(shaft0,.04,depth0-.013,shaft1,.755,depth1+.013);
   else portalBox(depth0-.013,.04,shaft0,depth1+.013,.755,shaft1);
   // 9 dressed masonry courses per support, with visible projecting joints.
   for(int course=0;course<9;++course){
    const double low=.07+course*.076;
    const double high=low+.012;
    const float shade=(course%2==0)?.74f:.62f;
    portalColor(shade,shade*.94f,shade*.84f);
    if(alongX)portalBox(jamb0-.006,low,depth0-.019,jamb1+.006,high,depth1+.019);
    else portalBox(depth0-.019,low,jamb0-.006,depth1+.019,high,jamb1+.006);
   }
   // Narrow vertical recessed field with stone side beads on both faces.
   portalColor(.30f,.34f,.39f);
   if(alongX){
    portalBox(shaft0+.009,.13,depth0-.021,shaft1-.009,.70,depth0-.016);
    portalBox(shaft0+.009,.13,depth1+.016,shaft1-.009,.70,depth1+.021);
   }else{
    portalBox(depth0-.021,.13,shaft0+.009,depth0-.016,.70,shaft1-.009);
    portalBox(depth1+.016,.13,shaft0+.009,depth1+.021,.70,shaft1-.009);
   }
  }
  // A double-height continuous cornice connects the two shafts over the
  // crown, replacing the visually detached rectangular beam silhouette.
  for(int band=0;band<2;++band){
   const double z0=b.z0+.016+band*.041;
   const double z1=z0+.014;
   const double projection=.018+band*.007;
   portalColor(band?.61f:.74f,band?.59f:.70f,band?.54f:.62f);
   if(alongX)portalBox(start-.018,z0,depth0-projection,
                                      end+.018,z1,depth1+projection);
   else portalBox(depth0-projection,z0,start-.018,
                                 depth1+projection,z1,end+.018);
  }
  // A stone seam at the apex visually joins the two sloping reveals.
  portalColor(.72f,.67f,.59f);
  if(alongX)portalBox(middle-.018,b.z0-.018,depth0-.004,
                                     middle+.018,b.z0+.010,depth1+.004);
  else portalBox(depth0-.004,b.z0-.018,middle-.018,
                                depth1+.004,b.z0+.010,middle+.018);
  if(!portalStones.empty()){
   glBegin(GL_QUADS);
   for(const auto& stone:portalStones){
    glColor3f(stone.r,stone.g,stone.b);
    emitArchitecturalTexturedBox(stone.x0,stone.y0,stone.z0,
                                 stone.x1,stone.y1,stone.z1);
   }
   glEnd();
  }

 }
 // v0.53: keep the door portal state isolated from later draw calls.
 // v0.52: disable texturing before drawing emissive-colored portal details.
 // Otherwise the currently bound stone texture multiplies the light color,
 // causing dark/flickering-looking strips as texture coordinates carry over.
 glDisable(GL_TEXTURE_2D);
 // v0.51: paired vertical guide lights on actual portal jambs. Both
 // strips are contained in the shared collision solids; no new geometry
 // intrudes into the passage. Skip all freestanding room fixtures.
 for(const auto& b:solids){
  const double sx=b.x1-b.x0,sy=b.y1-b.y0;
  if(b.z0>.04 || b.z1<.80 || b.z1>.90)continue;
  if(sx<.11 && sy>.20 && sy<.30){
   const double cx=(b.x0+b.x1)*.5,cy=(b.y0+b.y1)*.5;
   glColor3f(.08f,.30f,.52f);
   architecturalBox(cx-.012,.13,cy-.018,cx+.012,.75,cy+.018);
   glColor3f(.24f,.72f,.95f);
   architecturalBox(cx-.005,.19,cy-.010,cx+.005,.69,cy+.010);
  }else if(sy<.11 && sx>.20 && sx<.30){
   const double cx=(b.x0+b.x1)*.5,cy=(b.y0+b.y1)*.5;
   glColor3f(.08f,.30f,.52f);
   architecturalBox(cx-.018,.13,cy-.012,cx+.018,.75,cy+.012);
   glColor3f(.24f,.72f,.95f);
   architecturalBox(cx-.010,.19,cy-.005,cx+.010,.69,cy+.005);
  }
 }
 // v0.54: outward-facing portal beacons. Previous luminous bars were
 // buried within the opaque jamb meshes and could disappear completely.
 // Place these shallow overlays just outside the visible jamb faces, with
 // a small separation to avoid coplanar depth fighting. These are purely
 // decorative and do not modify the physics/collision representation.
 for(const auto& b:solids){
  const double sx=b.x1-b.x0,sy=b.y1-b.y0;
  if(b.z0>.04 || b.z1<.80 || b.z1>.90)continue;
  glColor3f(.12f,.48f,.78f);
  if(sx<.11 && sy>.20 && sy<.30){
   const double cx=(b.x0+b.x1)*.5;
   architecturalBox(cx-.009,.19,b.y0-.003,cx+.009,.70,b.y0-.001);
   architecturalBox(cx-.009,.19,b.y1+.001,cx+.009,.70,b.y1+.003);
  }else if(sy<.11 && sx>.20 && sx<.30){
   const double cy=(b.y0+b.y1)*.5;
   architecturalBox(b.x0-.003,.19,cy-.009,b.x0-.001,.70,cy+.009);
   architecturalBox(b.x1+.001,.19,cy-.009,b.x1+.003,.70,cy+.009);
  }
 }
 // v0.50: luminous inset on actual structural portal lintels only.
 // Inset geometry stays inside the shared collision solid, so it cannot
 // introduce invisible obstructions or obstruct the traversable opening.
 glDisable(GL_TEXTURE_2D);
 for(const auto& b:solids){
  if(b.z0 < .85 || b.z1 < .95)continue; // lintels, not jambs or props
  const double cx=(b.x0+b.x1)*.5,cy=(b.y0+b.y1)*.5;
  const double spanX=b.x1-b.x0,spanY=b.y1-b.y0;
  glColor3f(.12f,.53f,.83f);
  if(spanX>spanY){
   architecturalBox(cx-spanX*.34,b.z0+.012,cy-.008,cx+spanX*.34,b.z0+.037,cy+.008);
  }else{
   architecturalBox(cx-.008,b.z0+.012,cy-spanY*.34,cx+.008,b.z0+.037,cy+spanY*.34);
  }
 }
 // v2.59.42: the physical portal lintel gets a visible stone keystone
 // band on its underside. Geometry remains wholly inside the existing
 // lintel collision volume: it cannot block or narrow the door opening.
 glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,architecturalTextures[0]);
 const unsigned portalTint=fixtureHash(x,y,0u);
 const float warmStone=(portalTint&1u)?1.0f:.88f;
 glColor3f(.80f*warmStone,.73f*warmStone,.61f*warmStone);
 for(const auto& b:solids){
  if(b.z0<.85||b.z1<.95)continue;
  const double dx=b.x1-b.x0,dy=b.y1-b.y0;
  if(dx>dy && dx>.25){
   const double mid=(b.x0+b.x1)*.5;
   architecturalTexturedBox(mid-.055,b.z0+.001,b.y0+.001,mid+.055,b.z0+.017,b.y1-.001);
  }else if(dy>dx && dy>.25){
   const double mid=(b.y0+b.y1)*.5;
   architecturalTexturedBox(b.x0+.001,b.z0+.001,mid-.055,b.x1-.001,b.z0+.017,mid+.055);
  }
 }
 // v2.423: portal-owned Gothic elevation. Use the *actual* lintel and
 // jamb solids as attachment anchors; the doorway's collision volume and
 // clear walkable aperture remain unchanged. Face-mounted arch stones stay
 // within the lintel's vertical interval, avoiding the floating decoration
 // that the previous version placed above its supporting masonry.
 for(const auto& b:solids){
  if(b.z0<.85 || b.z1<.95)continue;
  const double dx=b.x1-b.x0,dy=b.y1-b.y0;
  const bool alongX=dx>dy && dx>.55;
  const bool alongY=dy>dx && dy>.55;
  if(!alongX && !alongY)continue;
  const double span=alongX?dx:dy;
  const double mid=alongX?(b.x0+b.x1)*.5:(b.y0+b.y1)*.5;
  const double half=std::min(.39,span*.38);
  // All Gothic hood masonry is carried by the existing collision lintel.
  const double spring=b.z0+.018;
  const double crown=std::min(b.z1-.025,b.z0+.135);
  if(crown<=spring+.025)continue;
  for(int face=-1;face<=1;face+=2){
   const double faceDepth=alongX?(face<0?b.y0-.004:b.y1+.004)
                                :(face<0?b.x0-.004:b.x1+.004);
   // v2.429: closed extruded Gothic mouldings on both faces of the
   // *actual* collision lintel. The depth stays outside the aperture and
   // the stone thickness is perpendicular to the slope, not axis-aligned.
   glBegin(GL_QUADS);
   for(int course=0;course<2;++course){
    const double courseOffset=course*.019;
    const double band=course==0?.014:.009;
    glColor3f((course?.43f:.69f)*warmStone,
              (course?.43f:.64f)*warmStone,(course?.46f:.58f)*warmStone);
    for(int side=-1;side<=1;side+=2){
     const double foot=mid+side*(half-courseOffset);
     const double depth0=faceDepth+(face<0?-.008:.001);
     const double depth1=faceDepth+(face<0?-.001:.008);
     gothicPortalAshlar(foot,spring,mid,crown,depth0,depth1,band,alongX,true);
    }
   }
   glEnd();
   // A restrained central keystone aligns with the actual lintel crown.
   glColor3f(.83f*warmStone,.77f*warmStone,.68f*warmStone);
   if(alongX)architecturalTexturedBox(mid-.025,crown-.015,faceDepth-.005,
                                       mid+.025,crown+.010,faceDepth+.005);
   else architecturalTexturedBox(faceDepth-.005,crown-.015,mid-.025,
                                  faceDepth+.005,crown+.010,mid+.025);
  }
 }
 // v2.490: three consecutive portal masonry passes use a single textured
 // GL_QUADS batch. Preserve each stone, its tint, and emission order; the
 // portal jambs, engraving, and chisel accents never change texture.
 glEnable(GL_TEXTURE_2D);
 glBegin(GL_QUADS);
 // v2.423: engaged portal jamb courses. Restrict them to the actual
 // vertical jamb solids, rather than guessing the position of the opening.
 for(const auto& b:solids){
  const double dx=b.x1-b.x0,dy=b.y1-b.y0;
  if(b.z0>.22 || b.z1<.78 || b.z1>.96)continue;
  const bool alongX=dx<.12 && dy>.08 && dy<.35;
  const bool alongY=dy<.12 && dx>.08 && dx<.35;
  if(!alongX && !alongY)continue;
  glColor3f(.58f*warmStone,.55f*warmStone,.53f*warmStone);
  for(int band=0;band<5;++band){
   const double z=b.z0+(b.z1-b.z0)*(.14+.15*band);
   // Small horizontal joint courses break up the otherwise pale monolith.
   if(alongX)emitArchitecturalTexturedBox(b.x0-.004,z,b.y0-.003,
                                      b.x1+.004,z+.012,b.y1+.003);
   else emitArchitecturalTexturedBox(b.x0-.003,z,b.y0-.004,
                                  b.x1+.003,z+.012,b.y1+.004);
  }
 }
 // v2.59.61: shallow recessed lintel engraving, inside the existing solid.
 glColor3f(.31f,.36f,.42f);
 for(const auto& b:solids){
  if(b.z0<.85||b.z1<.95)continue;
  const double dx=b.x1-b.x0,dy=b.y1-b.y0;
  if(dx>.40 && dx>dy)emitArchitecturalTexturedBox(b.x0+dx*.22,b.z0+.018,b.y0+.003,b.x0+dx*.78,b.z0+.024,b.y1-.003);
  else if(dy>.40 && dy>dx)emitArchitecturalTexturedBox(b.x0+.003,b.z0+.018,b.y0+dy*.22,b.x1-.003,b.z0+.024,b.y0+dy*.78);
 }
 // v2.59.62: paired lintel-end chisel accents; no passage intrusion.
 glColor3f(.54f,.53f,.49f);
 for(const auto& b:solids){
  if(b.z0<.85||b.z1<.95)continue;
  const double dx=b.x1-b.x0,dy=b.y1-b.y0;
  if(dx>.55 && dx>dy){
   for(double t : {.16,.84}){
    const double c=b.x0+dx*t;
    emitArchitecturalTexturedBox(c-.009,b.z0+.025,b.y0+.004,c+.009,b.z0+.032,b.y1-.004);
   }
  }else if(dy>.55 && dy>dx){
   for(double t : {.16,.84}){
    const double c=b.y0+dy*t;
    emitArchitecturalTexturedBox(b.x0+.004,b.z0+.025,c-.009,b.x1-.004,b.z0+.032,c+.009);
   }
  }
 }
 glEnd();
 glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(previousTexture));
 if(textureWasEnabled)glEnable(GL_TEXTURE_2D);else glDisable(GL_TEXTURE_2D);
}
// v2.426: solid triangular Gothic window spandrel, not a staircase of
// overlapping rectangular boxes. Two triangular faces and three edge faces
// form a closed prism. The renderer uses the same material/UV convention as
// architecturalTexturedBox, and both wall orientations share this geometry.
void gothicWindowSpandrel(double x0,double x1,double z0,double z1,
                          double edge,double center,double spring,double crown,
                          bool horizontal){
 const double a[3]={edge,edge,center};
 const double h[3]={spring,crown,crown};
 auto emit=[&](int i,double depth){
  const double px=horizontal?depth:a[i];
  const double pz=horizontal?a[i]:depth;
  glTexCoord2d(a[i],h[i]);vertex(px,h[i],pz);
 };
 glBegin(GL_TRIANGLES);
 for(int i : {0,2,1})emit(i,horizontal?x0:z0);
 for(int i : {0,1,2})emit(i,horizontal?x1:z1);
 glEnd();
 glBegin(GL_QUADS);
 for(int i=0;i<3;++i){
  const int j=(i+1)%3;
  emit(i,horizontal?x0:z0);emit(j,horizontal?x0:z0);
  emit(j,horizontal?x1:z1);emit(i,horizontal?x1:z1);
 }
 glEnd();
}
void drawWindowSector(const World& w,int x,int y){
 // v2.427: window aperture geometry is only valid for actual W sectors.
 if(w.rows[y][x]!='W')return;
 const bool horizontal=!w.solid(x-1,y)&&!w.solid(x+1,y);
 const bool vertical=!w.solid(x,y-1)&&!w.solid(x,y+1);
 if(!horizontal&&!vertical)return;
 glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,architecturalTextures[0]);
 glColor3f(.67f,.73f,.79f);
 // v2.487: batch the four window-frame blocks under one material state.
 glBegin(GL_QUADS);
 if(horizontal){
  emitArchitecturalTexturedBox(x+.42,0,y,x+.58,.32,y+1);
  emitArchitecturalTexturedBox(x+.42,.79,y,x+.58,1.0,y+1);
  emitArchitecturalTexturedBox(x+.42,.32,y,x+.58,.79,y+.15);
  emitArchitecturalTexturedBox(x+.42,.32,y+.85,x+.58,.79,y+1);
 }else{
  emitArchitecturalTexturedBox(x,0,y+.42,x+1,.32,y+.58);
  emitArchitecturalTexturedBox(x,.79,y+.42,x+1,1.0,y+.58);
  emitArchitecturalTexturedBox(x,.32,y+.42,x+.15,.79,y+.58);
  emitArchitecturalTexturedBox(x+.85,.32,y+.42,x+1,.79,y+.58);
 }
 glEnd();
 // v2.425: physically aligned Gothic window reveal. The opening spans
 // 0.15..0.85 laterally and 0.32..0.79 vertically. Keep its center open:
 // tapered stone spandrels meet at the apex just below the existing lintel.
 // Use the same coordinates for both wall orientations and the face mouldings.
 // v2.426: two closed triangular spandrels give the opening an exact
 // pointed profile, eliminating 48 block courses and their jagged edges.
 constexpr double kSpring=.565, kCrown=.79;
 constexpr double kLeft=.15, kRight=.85, kCenter=.5;
 const unsigned surroundSeed=fixtureHash(x,y,17);
 glColor3f(.53f,.56f,.61f);
 if(horizontal){
  gothicWindowSpandrel(x+.42,x+.58,0,0,y+kLeft,y+kCenter,kSpring,kCrown,true);
  gothicWindowSpandrel(x+.42,x+.58,0,0,y+kRight,y+kCenter,kSpring,kCrown,true);
 }else{
  gothicWindowSpandrel(0,0,y+.42,y+.58,x+kLeft,x+kCenter,kSpring,kCrown,false);
  gothicWindowSpandrel(0,0,y+.42,y+.58,x+kRight,x+kCenter,kSpring,kCrown,false);
 }
 // v2.427: use directional four-sided reveal strips instead of
 // axis-aligned bounding boxes around each diagonal. Bounding boxes made
 // the mouldings much thicker than specified and visually stair-stepped.
 // Each strip is a thin quadrilateral following the exact Gothic slope.
 glColor3f(.71f,.69f,.64f);
 // v2.487: four sloping reveal strips use one textured draw call.
 glBegin(GL_QUADS);
 for(int side=-1;side<=1;side+=2){
  const double edge=side<0?kLeft:kRight;
  for(int face=0;face<2;++face){
   const double depth=horizontal?(face==0?x+.398:x+.602)
                                :(face==0?y+.398:y+.602);
   constexpr double trim=.010;
   // Jointed hood stones retain the exact aperture profile and draw batch.
   for(int course=0;course<4;++course){
    const double t0=(course+(course? .025:0.))/4.;
    const double t1=(course+1-(course<3? .025:0.))/4.;
    const float tone=.64f+.014f*float((surroundSeed+course*7u+(side+1)*3u)&7u);
    glColor3f(tone,tone*.97f,tone*.91f);
    for(int sign : {-1,1}){
     const double lateral=edge+(kCenter-edge)*t0+sign*trim;
     const double height=kSpring+(kCrown-kSpring)*t0;
     if(horizontal){
      glTexCoord2d(lateral,height);vertex(depth,height,y+lateral);
     }else{
      glTexCoord2d(lateral,height);vertex(x+lateral,height,depth);
     }
    }
    for(int sign : {1,-1}){
     const double lateral=edge+(kCenter-edge)*t1+sign*trim;
     const double height=kSpring+(kCrown-kSpring)*t1;
     if(horizontal){
      glTexCoord2d(lateral,height);vertex(depth,height,y+lateral);
     }else{
      glTexCoord2d(lateral,height);vertex(x+lateral,height,depth);
     }
    }
   }
   // Connected twin-lancet heads leave open glass between slim stone ribs.
   // Both faces share stations; no new material switch or draw submission.
   auto traceryVertex=[&](double u,double h){
    glTexCoord2d(u,h);
    if(horizontal)vertex(depth,h,y+u);else vertex(x+u,h,depth);
   };
   glColor3f(.57f,.56f,.52f);
   const double innerCenter=(edge+kCenter)*.5;
   for(double foot : {edge,kCenter}){
    traceryVertex(foot-.005,.49);traceryVertex(foot+.005,.49);
    traceryVertex(innerCenter+.005,.61);traceryVertex(innerCenter-.005,.61);
   }
  }
 }
 glEnd();
 // The recessed sill supports paired springers and the slim center mullion.
 // All detail remains inside the collision-solid window sector.
 glColor3f(.47f,.49f,.53f);
 // v2.487: sill and both springers share one draw call.
 glBegin(GL_QUADS);
 if(horizontal){
  emitArchitecturalTexturedBox(x+.399,.315,y+.145,x+.601,.336,y+.855);
  for(double u : {kLeft,kCenter,kRight})
   emitArchitecturalTexturedBox(x+.399,.336,y+u-.008,x+.601,u==kCenter?.49:kSpring,y+u+.008);
 }else{
  emitArchitecturalTexturedBox(x+.145,.315,y+.399,x+.855,.336,y+.601);
  for(double u : {kLeft,kCenter,kRight})
   emitArchitecturalTexturedBox(x+u-.008,.336,y+.399,x+u+.008,u==kCenter?.49:kSpring,y+.601);
 }
 glEnd();
 glDisable(GL_TEXTURE_2D);
}
// v2.57.9: real portal geometry owns the opening. Decorative wall bays on
// the neighboring solid tile must not project opaque panels across it.
// Detect the lintel in the SAME architectureSolids data used for collision
// and rendering, rather than guessing from corridor zoning.
bool facesActualDoorPortal(const World& w,int x,int y,int face){
 const int nx=x+(face==0?-1:face==1?1:0);
 const int ny=y+(face==2?-1:face==3?1:0);
 if(nx<0 || ny<0 || nx>=w.width() || ny>=w.height())return false;
 if(w.rows[ny][nx]!='.')return false;
 // v2.467: Seven independent wall passes previously reconstructed the
 // same portal collision vector for each adjacent face every frame.
 // Cache the exact original lintel predicate per neighboring tile. The
 // cache is reset at renderScene entry and cannot persist across worlds.
 const int idx=architecturalQueryCache.index(w,nx,ny);
 if(idx>=0){
  const signed char cached=architecturalQueryCache.portalLintels[size_t(idx)];
  if(architecturalQueryCache.lintelReady[size_t(idx)]==architecturalQueryCache.frameEpoch)return cached!=0;
 }
 bool hasLintel=false;
 if(mayHaveArchitectureSolids(w,nx,ny)){
  for(const auto& b:cachedArchitectureSolids(w,nx,ny)){
   if(b.z0>=.82 && b.z1>=.90 && b.z1<=1.05 && b.x1>b.x0 && b.y1>b.y0){hasLintel=true;break;}
  }
 }
 if(idx>=0){architecturalQueryCache.portalLintels[size_t(idx)]=hasLintel?1:0;architecturalQueryCache.lintelReady[size_t(idx)]=architecturalQueryCache.frameEpoch;}
 return hasLintel;
}
void wallMountedBox(int x,int y,int face,double lateral0,double lateral1,double depth0,double depth1,double low,double high){
 if(face==0)architecturalTexturedBox(x-depth1,low,y+lateral0,x-depth0,high,y+lateral1);
 if(face==1)architecturalTexturedBox(x+1+depth0,low,y+lateral0,x+1+depth1,high,y+lateral1);
 if(face==2)architecturalTexturedBox(x+lateral0,low,y-depth1,x+lateral1,high,y-depth0);
 if(face==3)architecturalTexturedBox(x+lateral0,low,y+1+depth0,x+lateral1,high,y+1+depth1);
}
// v2.458: same wall-local transform, but emits into an existing textured
// GL_QUADS batch. Never change texture bindings inside an open batch.
void emitWallMountedBox(int x,int y,int face,double lateral0,double lateral1,double depth0,double depth1,double low,double high){
 if(face==0)emitArchitecturalTexturedBox(x-depth1,low,y+lateral0,x-depth0,high,y+lateral1);
 if(face==1)emitArchitecturalTexturedBox(x+1+depth0,low,y+lateral0,x+1+depth1,high,y+lateral1);
 if(face==2)emitArchitecturalTexturedBox(x+lateral0,low,y-depth1,x+lateral1,high,y-depth0);
 if(face==3)emitArchitecturalTexturedBox(x+lateral0,low,y+1+depth0,x+lateral1,high,y+1+depth1);
}
// v0.9.65: animated decor is wall-mounted, never placed in traversable tiles.
// Prevents camera clipping and opaque full-screen obstructions from v0.9.64.
void drawAmbientProp(const World& w,int x,int y,int palette,float light,unsigned ticks){
 const unsigned h=fixtureHash(x,y,palette);
 const int zone=wallZone(w,x,y);
 if(zone!=1 && zone!=2)return; // Never put glowing terminals on circulation walls.
 if(h%(zone==2?5u:13u)!=0u)return;
 const float pulse=.72f+.28f*std::sin(float(ticks)*.0035f+float(h%19u));
 const int theme=palette%4;
 glEnable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);
 glBindTexture(GL_TEXTURE_2D,architecturalTextures[0]);
 // This function is called only for SOLID wall cells. Each fixture is shallow
 // and mounted high enough to preserve the player's walking/aiming sightline.
 for(int face=0;face<4;++face){
  const int nx=x+(face==0?-1:face==1?1:0);
  const int ny=y+(face==2?-1:face==3?1:0);
  if(w.solid(nx,ny)||spatialZone(w,nx,ny)!=zone)continue;
  const int purpose=roomPurpose(w,nx,ny,palette);
  if(zone==1 && purpose!=3 && purpose!=5)continue; // controls only in command/reactor rooms
  const float accent=theme==0?.65f:theme==1?.46f:theme==2?.88f:.62f;
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[0]);
  glColor3f(.15f*light,.19f*light,.23f*light);
  wallMountedBox(x,y,face,.32,.68,.004,.032,.70,.88);
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[1]);
  glColor3f((theme==3?.86f:.15f)*light*pulse,accent*light*pulse,
            (theme==1?.82f:.66f)*light*pulse);
  wallMountedBox(x,y,face,.38,.62,.034,.041,.75,.83);
 }
}
// v0.47.0: deterministic, theme-aware monumental wall lighting. All detail is
// attached to solid wall cells and remains outside the walkable tile grid.
// The two-tone frame, inset illuminated channel and top/bottom stone cornices
// give each generated district a readable silhouette without external assets.
void drawMonumentalLightRibs(const World& w,int x,int y,int palette,float light,unsigned ticks){
 const unsigned h=fixtureHash(x/3,y/3,palette);
 const int theme=((palette%4)+4)%4;
 const float pulse=.91f+.09f*std::sin(float(ticks)*.0017f+float(h%17u));
 glEnable(GL_TEXTURE_2D);
 for(int face=0;face<4;++face){
  const int nx=x+(face==0?-1:face==1?1:0);
  const int ny=y+(face==2?-1:face==3?1:0);
  if(w.solid(nx,ny))continue;
  if(facesActualDoorPortal(w,x,y,face))continue;
  const int zone=spatialZone(w,nx,ny);
  // Reserve sparse light ribs for the important room/threshold facades.
  if(zone==0 || ((fixtureHash(x,y,palette)+unsigned(face)*7u)%4u)!=0u)continue;
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[0]);
  glColor3f(.29f*light,.32f*light,.38f*light);
  wallMountedBox(x,y,face,.27,.73,.003,.018,.12,.91);
  glColor3f(.68f*light,.57f*light,.40f*light);
  wallMountedBox(x,y,face,.25,.75,.020,.044,.84,.91);
  wallMountedBox(x,y,face,.25,.75,.020,.044,.12,.19);
  glColor3f(.08f,.10f,.13f);
  wallMountedBox(x,y,face,.39,.61,.045,.055,.27,.80);
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[1]);
  const float r=theme==0?1.0f:theme==1?.24f:theme==2?.84f:.78f;
  const float g=theme==0?.48f:theme==1?.73f:theme==2?.30f:.36f;
  const float b=theme==0?.12f:theme==1?1.0f:theme==2?.95f:.98f;
  glColor3f(r*pulse,g*pulse,b*pulse);
  wallMountedBox(x,y,face,.43,.57,.057,.066,.30,.77);
 }
 glDisable(GL_TEXTURE_2D);
}
void drawArchitecture(const World& w,int x,int y,int palette,float light){
 const unsigned h=fixtureHash(x,y,palette);
 const bool exposed[4]={!w.solid(x-1,y),!w.solid(x+1,y),!w.solid(x,y-1),!w.solid(x,y+1)};
 // Draw on *every* exposed wall, with one prominent structural support per
 // alternating cell and one large emissive fixture on the other cells.
 const float illumination=std::clamp(light*2.3f,.65f,1.45f);
 glEnable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);
 for(int face=0;face<4;++face){
  if(!exposed[face])continue;
  const int zone=spatialZone(w,x+(face==0?-1:face==1?1:0),y+(face==2?-1:face==3?1:0));
  // Corridors: occasional structural support; rooms: functional fixtures;
  // alcoves: service panels; thresholds: door frames.
  const unsigned density=zone==0?11u:zone==1?5u:zone==2?3u:7u;
  if(((h>>4)+static_cast<unsigned>(face)*11u)%density!=0u)continue;
  const int purpose=roomPurpose(w,x+(face==0?-1:face==1?1:0),y+(face==2?-1:face==3?1:0),palette);
  const unsigned style=zone==0?0u:zone==2?5u:purpose==4?1u:purpose==2?2u:purpose==3||purpose==5?5u:3u;
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[style<3?2:0]);
  if(style<3){
   // Strong silhouette: full-height buttress projects 0.17 units into corridor.
   glColor3f(.65f*illumination,.72f*illumination,.80f*illumination);
   wallMountedBox(x,y,face,.34,.66,.012,.085,.08,.92);
   glColor3f(.22f*illumination,.28f*illumination,.34f*illumination);
   wallMountedBox(x,y,face,.31,.69,.085,.10,.10,.17);
   wallMountedBox(x,y,face,.31,.69,.085,.10,.83,.90);
  }else{
   // Large high-contrast lamp housing with a bright colored front face.
   glColor3f(.16f,.20f,.26f);
   wallMountedBox(x,y,face,.33,.67,.012,.055,.39,.76);
   const float r=(palette%3==0?1.f:.25f),g=(palette%3==1?1.f:.80f),b=(palette%3==2?1.f:.42f);
   glBindTexture(GL_TEXTURE_2D,architecturalTextures[1]);
   glColor3f(r,g,b);
   wallMountedBox(x,y,face,.37,.63,.058,.068,.44,.71);
   glBindTexture(GL_TEXTURE_2D,architecturalTextures[2]);
   glColor3f(.92f,.93f,.85f);
   wallMountedBox(x,y,face,.34,.66,.070,.078,.72,.76);
  }
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[2]);
  // v0.9.48: distinctive mechanical wall bays, piping and bright doorway frames.
  // Wall mounted only; no traversable cell is converted into collision geometry.
  if(zone==2 && (h+face*11u)%5u==0u){
   glColor3f(.16f*illumination,.19f*illumination,.24f*illumination);
   wallMountedBox(x,y,face,.10,.90,.015,.11,.12,.87);
   for(int pipe=0;pipe<3;++pipe){
    const float accent=pipe==1?.78f:.43f;
    glColor3f(accent*illumination,.56f*illumination,.29f*illumination);
    wallMountedBox(x,y,face,.20+pipe*.19,.26+pipe*.19,.115,.17,.18,.83);
   }
   glColor3f(.87f,.28f,.13f);
   wallMountedBox(x,y,face,.20,.80,.172,.182,.69,.76);
  }
  // v1.83: threshold zoning does not imply an actual door. Never emit
  // door-jamb silhouettes from generic architectural wall decoration.
  // Continuous lintel / overhead beam across the upper edge of wall face.
  glColor3f(.53f*illumination,.43f*illumination,.31f*illumination);
  wallMountedBox(x,y,face,.10,.90,.01,.065,.92,.99);
 }
}
// v0.31: silhouette-first, multi-layer architectural relief. Geometry projects
// only 0.095 units from solid wall faces; walkability is unchanged.
// District-coherent designs share a vocabulary across adjacent wall tiles.
void drawMonumentalRelief(const World& w,int x,int y,int palette,float illumination){
 const int dx=x>=0?x/7:(x-6)/7,dy=y>=0?y/7:(y-6)/7;
 const unsigned district=fixtureHash(dx,dy,palette);
 const int style=int(district%4u);
 glEnable(GL_TEXTURE_2D);
 for(int face=0;face<4;++face){
  const int nx=x+(face==0?-1:face==1?1:0),ny=y+(face==2?-1:face==3?1:0);
  if(w.solid(nx,ny))continue;
  if(facesActualDoorPortal(w,x,y,face))continue;
  const float v=std::clamp(illumination,0.25f,1.30f);
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[2]);
  glColor3f(.55f*v,.60f*v,.66f*v);
  // Deep wall pilasters and cornice create genuine 3D silhouettes.
  wallMountedBox(x,y,face,.035,.12,.009,.065,.04,.96);
  wallMountedBox(x,y,face,.88,.965,.009,.065,.04,.96);
  wallMountedBox(x,y,face,.015,.985,.012,.077,.88,.975);
  wallMountedBox(x,y,face,.02,.98,.012,.060,.055,.105);
  if(style==0 || style==1){
   // Stepped arch: paired shoulders, layered springers and raised keystone.
   glColor3f(.38f*v,.46f*v,.54f*v);
   wallMountedBox(x,y,face,.16,.25,.025,.075,.18,.69);
   wallMountedBox(x,y,face,.75,.84,.025,.075,.18,.69);
   wallMountedBox(x,y,face,.19,.36,.035,.086,.68,.76);
   wallMountedBox(x,y,face,.64,.81,.035,.086,.68,.76);
   wallMountedBox(x,y,face,.32,.68,.037,.092,.75,.82);
   glColor3f(.78f*v,.70f*v,.47f*v);
   wallMountedBox(x,y,face,.455,.545,.094,.102,.77,.87);
  }else if(style==2){
   // Reinforced industrial megastructure: heavy ribs and bolted crossbeam.
   glColor3f(.29f*v,.39f*v,.47f*v);
   for(int rib=0;rib<3;++rib){
    const double u=.21+rib*.27;
    wallMountedBox(x,y,face,u,u+.065,.032,.087,.16,.85);
    wallMountedBox(x,y,face,u-.02,u+.085,.088,.096,.28,.32);
   }
   wallMountedBox(x,y,face,.12,.88,.040,.092,.58,.66);
  }else{
   // Techno-gothic shrine: tall inset niche with emissive segmented core.
   glColor3f(.29f*v,.36f*v,.49f*v);
   wallMountedBox(x,y,face,.20,.30,.023,.080,.18,.83);
   wallMountedBox(x,y,face,.70,.80,.023,.080,.18,.83);
   wallMountedBox(x,y,face,.26,.74,.025,.083,.78,.86);
   glBindTexture(GL_TEXTURE_2D,architecturalTextures[1]);
   glColor3f(.14f*v,.85f*v,.98f*v);
   for(int i=0;i<4;++i)
    wallMountedBox(x,y,face,.43,.57,.084,.091,.26+i*.12,.31+i*.12);
  }
 }
}
bool outdoor(const World& w,int x,int y){
  return y>=0 && y<w.height() && x>=0 && x<(int)w.rows[y].size() && w.rows[y][x]=='O';
}
// v0.9.77: facade framing at real courtyard-facing exterior boundaries.
// Frames are wall-mounted, so collision and courtyard traversal stay unchanged.
void drawExteriorFacade(const World& w,int x,int y,float light){
 glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,architecturalTextures[2]);
 glColor3f(.53f*light,.56f*light,.59f*light);
 for(int face=0;face<4;++face){
  const int nx=x+(face==0?-1:face==1?1:0);
  const int ny=y+(face==2?-1:face==3?1:0);
  if(!outdoor(w,nx,ny))continue;
  // Repeating masonry/metal bays and a continuous load-bearing lintel.
  glBegin(GL_QUADS); // v2.484: one submission for three outer masonry blocks
  emitWallMountedBox(x,y,face,.04,.15,.008,.034,.03,.97);
  emitWallMountedBox(x,y,face,.85,.96,.008,.034,.03,.97);
  emitWallMountedBox(x,y,face,.04,.96,.008,.037,.86,.97);
  glEnd();
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[0]);
  glColor3f(.32f*light,.36f*light,.39f*light);
  glBegin(GL_QUADS);
  emitWallMountedBox(x,y,face,.24,.76,.006,.013,.36,.72);
  glEnd();
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[2]);
  glColor3f(.53f*light,.56f*light,.59f*light);
 }
 glDisable(GL_TEXTURE_2D);
}
// v0.9.76: composition-driven, collision-neutral architectural relief.
// Recesses are suggested by a framed, inset face on solid wall cells; none
// of these meshes occupy the navigable floor or change physics.
void drawComposedWall(const World& w,int x,int y,int palette,float illumination){
 const unsigned district=fixtureHash(x/7,y/7,palette);
 const int composition=int(district%3u);
 glEnable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);
 for(int face=0;face<4;++face){
  const int nx=x+(face==0?-1:face==1?1:0);
  const int ny=y+(face==2?-1:face==3?1:0);
  if(w.solid(nx,ny))continue;
  if(facesActualDoorPortal(w,x,y,face))continue;
  const int zone=spatialZone(w,nx,ny);
  // v1.81: architectural facade placement is valid on exposed corridor
  // walls too. These shallow wall-mounted reliefs do not change collision.
  // Doors are not consulted; facade ownership is based on the exposed face.
  const int purpose=roomPurpose(w,nx,ny,palette);
  const bool feature=(zone==0 || zone==3) ||
                     ((x*13+y*17+face*3)%4==0);
  if(!feature)continue;
  const float c=std::clamp(illumination,.25f,1.1f);
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[2]);
  glColor3f(.48f*c,.54f*c,.60f*c);
  // Deep pilasters at both edges, with top/bottom stone or metal stringcourses.
  glBegin(GL_QUADS); // v2.484: group outer frame geometry under one texture
  emitWallMountedBox(x,y,face,.07,.15,.006,.055,.08,.94);
  emitWallMountedBox(x,y,face,.85,.93,.006,.055,.08,.94);
  emitWallMountedBox(x,y,face,.07,.93,.006,.045,.83,.91);
  emitWallMountedBox(x,y,face,.07,.93,.006,.04,.12,.18);
  // A recessed-looking central bay: dark backing with a smaller inset
  // material. Both are offset from the wall to avoid coplanar z-fighting.
  glEnd();
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[0]);
  glColor3f(.19f*c,.23f*c,.28f*c);
  glBegin(GL_QUADS);
  emitWallMountedBox(x,y,face,.19,.81,.007,.011,.22,.80);
  glEnd();
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[purpose==4?2:1]);
  glColor3f(.53f*c,.63f*c,.70f*c);
  glBegin(GL_QUADS);
  if(composition==0){
   emitWallMountedBox(x,y,face,.25,.75,.014,.021,.28,.74);
   emitWallMountedBox(x,y,face,.25,.75,.023,.029,.46,.49);
  }else if(composition==1){
   for(int k=0;k<3;++k)emitWallMountedBox(x,y,face,.26+k*.17,.36+k*.17,.014,.022,.30,.73);
  }else{
   emitWallMountedBox(x,y,face,.27,.73,.014,.024,.31,.69);
   emitWallMountedBox(x,y,face,.34,.66,.026,.035,.57,.62);
  }
  glEnd();
 }
 glDisable(GL_TEXTURE_2D);
}
// v0.26.0 Architectural Renaissance: seed/palette-driven architectural grammar.
// Relief is anchored to SOLID map cells. Maximum projection is 0.075 tile,
// avoiding walkable-floor blockers and keeping the existing collision model.
// The three grammars have different silhouettes, not merely different colors.
// v0.56: large, high-contrast wall bays. These are actual projecting geometry,
// not a subtle texture adjustment. Kept on solid-wall faces only; no floor
// collision or door transforms are touched.
void drawCathedralPowerBays(const World& w,int x,int y,int palette,float light){
 // Batch consecutive relief blocks until the texture changes. Color changes
 // stay in the stream so face order, UVs and per-block shading are preserved.
 const float c=std::clamp(light,.38f,1.15f);
 glEnable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);
 for(int face=0;face<4;++face){
  const int nx=x+(face==0?-1:face==1?1:0);
  const int ny=y+(face==2?-1:face==3?1:0);
  if(w.solid(nx,ny))continue;
  if(facesActualDoorPortal(w,x,y,face))continue;
  const unsigned h=fixtureHash(x/3,y/3,palette+561+face*7);
  // Every exposed wall gets a substantial dark inset and broad metal ribs.
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[0]);
  glColor3f(.12f*c,.17f*c,.23f*c);
  wallMountedBox(x,y,face,.21,.79,.138,.148,.18,.83);
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[2]);
  glColor3f(.48f*c,.52f*c,.57f*c);
  glBegin(GL_QUADS); // v2.458: group identical-texture wall relief
  emitWallMountedBox(x,y,face,.12,.21,.149,.188,.10,.91);
  emitWallMountedBox(x,y,face,.79,.88,.149,.188,.10,.91);
  emitWallMountedBox(x,y,face,.12,.88,.149,.187,.84,.92);
  emitWallMountedBox(x,y,face,.12,.88,.149,.180,.10,.18);
  // v0.57: bold silhouette breaks and luminous horizontal power conduits.
  // Mounted entirely on existing solid-wall faces; no collision changes.
  glColor3f(.08f*c,.11f*c,.16f*c);
  emitWallMountedBox(x,y,face,.33,.67,.189,.215,.05,.23);
  emitWallMountedBox(x,y,face,.33,.67,.189,.215,.77,.96);
  glEnd();
  const bool warmConduit=(h&4u)!=0u;
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[1]);
  glColor3f((warmConduit?1.f:.16f)*c,(warmConduit?.53f:.86f)*c,(warmConduit?.16f:1.f)*c);
  glBegin(GL_QUADS); // v2.458: group identical-texture wall relief
  emitWallMountedBox(x,y,face,.24,.76,.216,.229,.13,.16);
  emitWallMountedBox(x,y,face,.24,.76,.216,.229,.86,.89);
  glEnd();
  // Alternate district-wide structural rhythm for immediately visible variation.
  if((fixtureHash(x/5,y/5,palette+570)&1u)==0u){
   glBindTexture(GL_TEXTURE_2D,architecturalTextures[2]);
   glColor3f(.65f*c,.52f*c,.33f*c);
   glBegin(GL_QUADS); // v2.458: group identical-texture wall relief
   emitWallMountedBox(x,y,face,.46,.54,.216,.235,.04,.13);
   emitWallMountedBox(x,y,face,.46,.54,.216,.235,.89,.98);
   glEnd();
  }
  // v1.83: wall-mounted Gothic tracery, not a free-standing doorway.
  // Keep the previously built relief, but visually close the bay so that
  // the frame cannot be mistaken for a traversable portal.
  const bool ceremonial=(fixtureHash(x/4,y/4,palette+580+face)&3u)==0u;
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[0]);
  glColor3f(.18f*c,.22f*c,.29f*c);
  wallMountedBox(x,y,face,.23,.77,.232,.237,.24,.80);
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[2]);
  glColor3f((ceremonial?.70f:.37f)*c,(ceremonial?.58f:.43f)*c,(ceremonial?.39f:.54f)*c);
  glBegin(GL_QUADS); // v2.458: group identical-texture wall relief
  emitWallMountedBox(x,y,face,.23,.30,.237,.254,.24,.80);
  emitWallMountedBox(x,y,face,.70,.77,.237,.254,.24,.80);
  emitWallMountedBox(x,y,face,.23,.77,.237,.255,.77,.83);
  emitWallMountedBox(x,y,face,.30,.70,.237,.257,.83,.88);
  emitWallMountedBox(x,y,face,.39,.61,.237,.259,.88,.94);
  // A substantial central crest gives distant walls a recognizable silhouette.
  glColor3f(.14f*c,.20f*c,.29f*c);
  emitWallMountedBox(x,y,face,.43,.57,.260,.274,.80,.95);
  glEnd();
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[1]);
  const bool hot=(h&8u)!=0u;
  glColor3f((hot?.95f:.12f)*c,(hot?.38f:.76f)*c,(hot?.10f:.96f)*c);
  wallMountedBox(x,y,face,.465,.535,.275,.283,.84,.91);
  // Low broad base breaks up the previous continuous brick-maze horizon.
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[2]);
  glColor3f(.31f*c,.36f*c,.43f*c);
  glBegin(GL_QUADS);
  emitWallMountedBox(x,y,face,.16,.84,.236,.251,.04,.10);
  // Large unmistakable cyan/amber vertical reactor windows, every third bay.
  if(h%3u!=0u){
   glEnd();
   glBindTexture(GL_TEXTURE_2D,architecturalTextures[1]);
   const bool amber=(h&8u)!=0u;
   glColor3f((amber?.95f:.18f)*c,(amber?.44f:.77f)*c,(amber?.12f:1.f)*c);
   glBegin(GL_QUADS);
   emitWallMountedBox(x,y,face,.44,.56,.189,.207,.23,.78);
   glColor3f((amber?.65f:.08f)*c,(amber?.20f:.37f)*c,(amber?.06f:.72f)*c);
   emitWallMountedBox(x,y,face,.28,.34,.189,.202,.28,.73);
   emitWallMountedBox(x,y,face,.66,.72,.189,.202,.28,.73);
   glEnd();
  }else{
   glColor3f(.67f*c,.58f*c,.43f*c);
   for(int i=0;i<4;++i){
    const double z=.27+i*.13;
    emitWallMountedBox(x,y,face,.29,.71,.189,.202,z,z+.042);
   }
   glEnd();
  }
 }
 glDisable(GL_TEXTURE_2D);
}
void drawRenaissanceFacade(const World& w,int x,int y,int palette,float light){
 const float c=std::clamp(light,.30f,1.25f);
 const unsigned district=fixtureHash(x/6,y/6,palette+260);
 const int grammar=int(district%3u); // fortress, techno-gothic, industrial
 glEnable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);
 for(int face=0;face<4;++face){
  const int nx=x+(face==0?-1:face==1?1:0);
  const int ny=y+(face==2?-1:face==3?1:0);
  if(w.solid(nx,ny))continue;
  if(facesActualDoorPortal(w,x,y,face))continue;
  const unsigned h=fixtureHash(x,y,palette+face*23+260);
  // Restrict elaborate bays to occasional faces; lightweight stringcourses
  // continue across the remainder to create an architectural rhythm.
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[2]);
  glColor3f(.43f*c,.47f*c,.52f*c);
  wallMountedBox(x,y,face,.01,.99,.006,.024,.90,.955);
  wallMountedBox(x,y,face,.01,.99,.006,.019,.055,.095);
  if(h%3u!=0u)continue;
  if(grammar==0){
   // Fortress: heavy paired pilasters and stepped corbel arch.
   glColor3f(.59f*c,.53f*c,.45f*c);
   wallMountedBox(x,y,face,.09,.19,.025,.067,.12,.86);
   wallMountedBox(x,y,face,.81,.91,.025,.067,.12,.86);
   for(int step=0;step<5;++step){
    const double inset=.12+step*.065;
    const double top=.76+step*.036;
    wallMountedBox(x,y,face,inset,inset+.09,.026,.064,top,top+.045);
    wallMountedBox(x,y,face,.91-inset,1.0-inset,.026,.064,top,top+.045);
   }
   glColor3f(.27f*c,.28f*c,.30f*c);
   wallMountedBox(x,y,face,.37,.63,.027,.036,.57,.67);
  }else if(grammar==1){
   // Techno-gothic: pointed stepped arch and a luminous central keystone.
   glColor3f(.36f*c,.44f*c,.55f*c);
   wallMountedBox(x,y,face,.13,.20,.025,.066,.16,.73);
   wallMountedBox(x,y,face,.80,.87,.025,.066,.16,.73);
   for(int step=0;step<5;++step){
    const double a=.17+step*.063;
    const double z=.70+step*.044;
    wallMountedBox(x,y,face,a,a+.075,.027,.064,z,z+.055);
    wallMountedBox(x,y,face,.925-a,1.0-a,.027,.064,z,z+.055);
   }
   glBindTexture(GL_TEXTURE_2D,architecturalTextures[1]);
   glColor3f(.23f*c,.88f*c,1.0f*c);
   wallMountedBox(x,y,face,.47,.53,.066,.075,.88,.945);
  }else{
   // Industrial: a framed reinforced bay, ribs and three machine panels.
   glColor3f(.42f*c,.48f*c,.51f*c);
   wallMountedBox(x,y,face,.09,.17,.026,.068,.16,.85);
   wallMountedBox(x,y,face,.83,.91,.026,.068,.16,.85);
   wallMountedBox(x,y,face,.12,.88,.027,.062,.80,.87);
   for(int k=0;k<3;++k){
    const double a=.23+k*.19;
    wallMountedBox(x,y,face,a,a+.14,.026,.040,.30,.69);
    glBindTexture(GL_TEXTURE_2D,architecturalTextures[0]);
    glColor3f(.19f*c,.26f*c,.30f*c);
    wallMountedBox(x,y,face,a+.025,a+.115,.041,.049,.36,.63);
    glBindTexture(GL_TEXTURE_2D,architecturalTextures[2]);
    glColor3f(.42f*c,.48f*c,.51f*c);
   }
  }
  // v0.30: district-coherent ornamental architecture. Each wall bay uses
  // a deterministic heraldic/mechanical motif. All relief is wall-mounted;
  // no new gameplay collision or portals are introduced.
  const int motif=int((district>>5)%4u);
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[2]);
  glColor3f(.34f*c,.37f*c,.41f*c);
  // Deep-set panel shadow and bevels increase silhouette readability.
  wallMountedBox(x,y,face,.28,.72,.027,.035,.30,.56);
  glColor3f(.67f*c,.62f*c,.52f*c);
  wallMountedBox(x,y,face,.30,.70,.036,.042,.535,.558);
  wallMountedBox(x,y,face,.30,.70,.036,.042,.305,.328);
  if(motif==0){ // heraldic stepped diamond
   for(int step=0;step<4;++step){
    const double inset=.035*step;
    wallMountedBox(x,y,face,.46-inset,.54+inset,.044,.053,.38+step*.028,.405+step*.028);
   }
  }else if(motif==1){ // mechanical cooling grille
   for(int step=0;step<5;++step)
    wallMountedBox(x,y,face,.34,.66,.044,.054,.345+step*.036,.36+step*.036);
  }else if(motif==2){ // vertical luminous reactor inlay
   glBindTexture(GL_TEXTURE_2D,architecturalTextures[1]);
   glColor3f(.22f*c,.78f*c,.95f*c);
   wallMountedBox(x,y,face,.48,.52,.044,.056,.34,.51);
  }else{ // shrine crest with crossed relief
   wallMountedBox(x,y,face,.46,.54,.044,.056,.34,.52);
   wallMountedBox(x,y,face,.36,.64,.044,.056,.41,.45);
  }
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[2]);
  glColor3f(.60f*c,.58f*c,.50f*c);
  // Vertical ribs and high frieze break the uniform tiled wall silhouette.
  for(int rib=0;rib<3;++rib){
   const double u=.24+rib*.26;
   wallMountedBox(x,y,face,u,u+.025,.025,.045,.60,.75);
  }
  wallMountedBox(x,y,face,.22,.78,.026,.047,.76,.785);
  // Rivets and material breaks shared across grammars.
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[2]);
  glColor3f(.75f*c,.68f*c,.50f*c);
  for(int k=0;k<2;++k)
   wallMountedBox(x,y,face,k==0?.12:.86,k==0?.145:.885,.068,.074,.19,.215);
 }
 glDisable(GL_TEXTURE_2D);
}
// v0.32: seeded architectural superstructure. Three-dimensional cornices,
// stacked buttress crowns, illuminated inset windows and reinforced lintels
// remain anchored to SOLID wall tiles. No new collision footprint is created.
void drawArchitecturalSuperstructure(const World& w,int x,int y,int palette,float light){
 const int districtX=x>=0?x/7:(x-6)/7;
 const int districtY=y>=0?y/7:(y-6)/7;
 const unsigned district=fixtureHash(districtX,districtY,palette);
 const int grammar=int((district>>9)%4u);
 const float c=std::clamp(light,.24f,1.2f);
 glEnable(GL_TEXTURE_2D);
 for(int face=0;face<4;++face){
  const int nx=x+(face==0?-1:face==1?1:0);
  const int ny=y+(face==2?-1:face==3?1:0);
  if(w.solid(nx,ny))continue;
  if(facesActualDoorPortal(w,x,y,face))continue;
  // The same district shares its structural language, but bay ornaments vary.
  const unsigned bay=fixtureHash(x,y,palette+face*29);
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[2]);
  glColor3f(.49f*c,.54f*c,.59f*c);
  // Three nested layers produce a clearly projecting crown silhouette.
  wallMountedBox(x,y,face,.015,.985,.075,.091,.925,.978);
  wallMountedBox(x,y,face,.045,.955,.093,.107,.868,.924);
  wallMountedBox(x,y,face,.085,.915,.109,.121,.823,.868);
  if(grammar==0){ // fortress: masonry buttresses with stepped capitals
   for(int k=0;k<2;++k){
    const double a=k==0?.035:.865;
    wallMountedBox(x,y,face,a,a+.10,.067,.095,.13,.82);
    wallMountedBox(x,y,face,a-.018,a+.118,.097,.116,.73,.80);
    wallMountedBox(x,y,face,a-.025,a+.125,.118,.129,.79,.83);
   }
  }else if(grammar==1){ // gothic: tiered lancet framing and luminous apex
   glColor3f(.35f*c,.45f*c,.61f*c);
   for(int k=0;k<4;++k){
    const double a=.18+k*.075;
    const double h=.63+k*.055;
    wallMountedBox(x,y,face,a,a+.065,.069,.104,h,h+.045);
    wallMountedBox(x,y,face,.935-a,1-a,.069,.104,h,h+.045);
   }
   glBindTexture(GL_TEXTURE_2D,architecturalTextures[1]);
   glColor3f(.20f*c,.83f*c,.97f*c);
   wallMountedBox(x,y,face,.475,.525,.107,.124,.80,.86);
  }else if(grammar==2){ // industrial: structural diagonal-like stepped braces
   glColor3f(.39f*c,.48f*c,.52f*c);
   for(int k=0;k<3;++k){
    const double z=.20+k*.20;
    wallMountedBox(x,y,face,.11,.23,.070+k*.007,.089+k*.007,z,z+.12);
    wallMountedBox(x,y,face,.77,.89,.070+k*.007,.089+k*.007,z,z+.12);
   }
   glBindTexture(GL_TEXTURE_2D,architecturalTextures[0]);
   glColor3f(.17f*c,.27f*c,.32f*c);
   wallMountedBox(x,y,face,.27,.73,.068,.083,.29,.66);
  }else{ // sanctuary: framed relief and a seeded heraldic inset
   glColor3f(.64f*c,.55f*c,.39f*c);
   wallMountedBox(x,y,face,.18,.82,.069,.095,.28,.73);
   glBindTexture(GL_TEXTURE_2D,architecturalTextures[0]);
   glColor3f(.18f*c,.22f*c,.27f*c);
   wallMountedBox(x,y,face,.23,.77,.096,.103,.34,.68);
   glBindTexture(GL_TEXTURE_2D,architecturalTextures[1]);
   glColor3f(.64f*c,.77f*c,.81f*c);
   const double a=(bay%2u)? .42:.36;
   wallMountedBox(x,y,face,a,1-a,.105,.119,.46,.56);
  }
  // Repeating machined fasteners reinforce the scale of the architecture.
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[2]);
  glColor3f(.68f*c,.69f*c,.62f*c);
  for(int k=0;k<3;++k){
   const double a=.19+k*.31;
   wallMountedBox(x,y,face,a,a+.025,.123,.130,.838,.86);
  }
 }
 glDisable(GL_TEXTURE_2D);
}
// v0.9.78: purposeful wall-integrated furnishings and facade glazing.
// All meshes are anchored to SOLID tiles, leaving traversable floor cells clear.
// Layer depths are strictly increasing to avoid coplanar face flicker.
void drawFunctionalInteriors(const World& w,int x,int y,int palette,float light){
 const float c=std::clamp(light,.30f,1.2f);
 glEnable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);
 for(int face=0;face<4;++face){
  const int nx=x+(face==0?-1:face==1?1:0);
  const int ny=y+(face==2?-1:face==3?1:0);
  if(w.solid(nx,ny))continue;
  if(facesActualDoorPortal(w,x,y,face))continue;
  const int zone=spatialZone(w,nx,ny);
  const int purpose=roomPurpose(w,nx,ny,palette);
  const unsigned h=fixtureHash(x,y,palette+face*13);
  // Regular facade bays: framed blue-grey glazing with a visible sill and lintel.
  // This is glazing on a wall, not yet a transparent opening through the wall.
  if(outdoor(w,nx,ny) && h%3u==0u){
   glBindTexture(GL_TEXTURE_2D,architecturalTextures[2]);
   glColor3f(.64f*c,.66f*c,.62f*c);
   wallMountedBox(x,y,face,.17,.83,.008,.028,.31,.78);
   glBindTexture(GL_TEXTURE_2D,architecturalTextures[0]);
   glColor3f(.14f*c,.28f*c,.37f*c);
   wallMountedBox(x,y,face,.21,.79,.030,.037,.35,.74);
   glBindTexture(GL_TEXTURE_2D,architecturalTextures[2]);
   glColor3f(.68f*c,.74f*c,.75f*c);
   wallMountedBox(x,y,face,.48,.52,.039,.048,.35,.74);
   wallMountedBox(x,y,face,.15,.85,.039,.050,.28,.33);
   continue;
  }
  if(zone!=1 || h%3u!=0u)continue;
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[2]);
  if(purpose==3 || purpose==5){
   // Control room: recessed instrument console, display and keypad bank.
   glColor3f(.30f*c,.34f*c,.39f*c);
   wallMountedBox(x,y,face,.14,.86,.009,.060,.20,.63);
   glBindTexture(GL_TEXTURE_2D,architecturalTextures[0]);
   glColor3f(.10f*c,.48f*c,.53f*c);
   wallMountedBox(x,y,face,.21,.61,.062,.070,.39,.57);
   glBindTexture(GL_TEXTURE_2D,architecturalTextures[1]);
   glColor3f(.75f*c,.62f*c,.29f*c);
   for(int k=0;k<3;++k)wallMountedBox(x,y,face,.65,.78,.063+k*.003,.071+k*.003,.28+k*.085,.31+k*.085);
  }else if(purpose==4 || purpose==2){
   // Storage/workshop: vertically organized shelving and compartment doors.
   glColor3f(.46f*c,.41f*c,.33f*c);
   wallMountedBox(x,y,face,.12,.88,.008,.042,.15,.81);
   glBindTexture(GL_TEXTURE_2D,architecturalTextures[0]);
   glColor3f(.23f*c,.29f*c,.32f*c);
   for(int k=0;k<3;++k)wallMountedBox(x,y,face,.16,.84,.044,.052,.28+k*.18,.32+k*.18);
   glBindTexture(GL_TEXTURE_2D,architecturalTextures[2]);
   glColor3f(.66f*c,.62f*c,.48f*c);
   for(int k=0;k<2;++k)wallMountedBox(x,y,face,.21+k*.33,.44+k*.33,.054,.061,.34,.45);
  }else{
   // Laboratory/service: panelled utilities and paired pipe runs.
   glColor3f(.48f*c,.55f*c,.57f*c);
   wallMountedBox(x,y,face,.16,.84,.009,.039,.24,.77);
   glBindTexture(GL_TEXTURE_2D,architecturalTextures[0]);
   glColor3f(.21f*c,.25f*c,.30f*c);
   wallMountedBox(x,y,face,.23,.77,.041,.048,.35,.66);
   glBindTexture(GL_TEXTURE_2D,architecturalTextures[1]);
   glColor3f(.52f*c,.69f*c,.64f*c);
   for(int k=0;k<3;++k)wallMountedBox(x,y,face,.28+k*.16,.33+k*.16,.050,.057,.41,.61);
  }
 }
 glDisable(GL_TEXTURE_2D);
}
// Ceiling coffers are restricted to flat, spacious indoor rooms; leave
// ramps, stair headroom and open-air courtyards untouched.
// v0.33: overhead vaulted ribs are true volumetric geometry, not painted decals.
// They are confined to unobstructed 3x3 indoor floor regions and occupy the
// top 0.16 world units, preserving player clearance and navigation geometry.
// v1.27: one roof composition per floor tile. Larger complete roofed chambers
// own their overhead space; nested 3/5/7-cell ornaments must not intersect
// the 9-cell cathedral vault or produce competing coplanar roof geometry.
// Return 9, 7, 5 or 0 (local ornament). This does not modify collision.
// v1.28: determine the roof that owns a tile using the *same* eligible
// anchor predicate as the drawing functions. A large roof takes precedence
// even when a smaller chamber's anchor is in an overlapping footprint.
// Unlike independent local checks this prevents cross-size roof collisions.
// v2.493: Summed-area indoor-floor mask shared by all roof and vault
// eligibility checks. A footprint query is four integer loads rather than
// 9/25/49/81 repeated solid/outdoor/row checks. Built once per render frame;
// never persists across procedural regeneration or map edits.
struct IndoorFootprintMask {
 const World* world=nullptr;
 std::uint32_t epoch=0;
 int width=0,height=0,stride=0;
 std::vector<int> prefix;
 void build(const World& w){
  const int ww=w.width(),hh=w.height();
  if(architecturalQueryCache.active && world==&w && epoch==architecturalQueryCache.frameEpoch &&
     width==ww && height==hh && !prefix.empty())return;
  world=&w;epoch=architecturalQueryCache.frameEpoch;
  width=ww;height=hh;stride=ww+1;
  prefix.assign(static_cast<size_t>(stride)*(hh+1),0);
  for(int y=0;y<hh;++y){
   int row=0;
   for(int x=0;x<ww;++x){
    // Original eligibility requires an actual '.' tile and non-solid,
    // non-outdoor status; preserve all three predicates.
    const bool eligible=x<int(w.rows[y].size()) && w.rows[y][x]=='.' &&
       !w.solid(x,y) && !outdoor(w,x,y);
    row+=eligible?0:1;
    prefix[static_cast<size_t>(y+1)*stride+x+1]=
       prefix[static_cast<size_t>(y)*stride+x+1]+row;
   }
  }
 }
 bool clear(const World& w,int cx,int cy,int radius){
  if(cx<radius||cy<radius||cx+radius>=w.width()||cy+radius>=w.height())return false;
  build(w);
  const int x0=cx-radius,y0=cy-radius,x1=cx+radius+1,y1=cy+radius+1;
  return prefix[static_cast<size_t>(y1)*stride+x1]-
         prefix[static_cast<size_t>(y0)*stride+x1]-
         prefix[static_cast<size_t>(y1)*stride+x0]+
         prefix[static_cast<size_t>(y0)*stride+x0]==0;
 }
};
IndoorFootprintMask indoorFootprintMask;
void invalidateIndoorFootprintMask(){indoorFootprintMask.world=nullptr;}
bool eligibleRoofAnchor(const World& w,int cx,int cy,int size){
 const int radius=size/2;
 if(cx<radius||cy<radius||cx+radius>=w.width()||cy+radius>=w.height())return false;
 if(cx%size!=radius||cy%size!=radius)return false;
 return indoorFootprintMask.clear(w,cx,cy,radius);
}
// Stable priority: larger eligible roofs own every tile in their footprint.
// Unlike independently selecting a roof for each tile, this is deterministic
// and does not let two different-size assemblies share the same space.
// v1.40: each roof size has exactly one grid-aligned anchor whose
// footprint can contain a given tile. Avoid scanning candidate centers
// and repeatedly testing impossible anchors on every rendered floor tile.
// This preserves the 9 > 7 > 5 priority and the existing eligibility rule.
int dominantRoofFootprint(const World& w,int x,int y){
 if(x<0||y<0||x>=w.width()||y>=w.height())return 0;
 const int cacheIndex=architecturalQueryCache.index(w,x,y);
 if(cacheIndex>=0 && architecturalQueryCache.dominantRoofReady[size_t(cacheIndex)]==architecturalQueryCache.frameEpoch)
  return architecturalQueryCache.dominantRoofs[size_t(cacheIndex)];
 const int result=[&](){
 for(int size : {9,7,5}){
  const int radius=size/2;
  const int cx=(x/size)*size+radius;
  const int cy=(y/size)*size+radius;
  if(eligibleRoofAnchor(w,cx,cy,size))return size;
 }
 return 0;
 }();
 if(cacheIndex>=0){
  architecturalQueryCache.dominantRoofs[size_t(cacheIndex)]=result;
  architecturalQueryCache.dominantRoofReady[size_t(cacheIndex)]=architecturalQueryCache.frameEpoch;
 }
 return result;
}
// A roof is drawn only when every tile of its footprint belongs to its
// size. This rejects partially occluded 5x5/7x7 assemblies entirely.
bool canDrawRoofAt(const World& w,int x,int y,int size){
 // Other sizes retain the original uncached behavior; never alias their keys.
 const int slot=size==5?0:size==7?1:size==9?2:-1;
 const int cacheIndex=slot<0?-1:architecturalQueryCache.index(w,x,y);
 if(cacheIndex>=0 && architecturalQueryCache.drawableRoofReady[size_t(slot)][size_t(cacheIndex)]==architecturalQueryCache.frameEpoch)
  return architecturalQueryCache.drawableRoofs[size_t(slot)][size_t(cacheIndex)]!=0;
 const bool result=[&](){
 if(!eligibleRoofAnchor(w,x,y,size))return false;
 const int radius=size/2;
 for(int dy=-radius;dy<=radius;++dy)for(int dx=-radius;dx<=radius;++dx)
  if(dominantRoofFootprint(w,x+dx,y+dy)!=size)return false;
 return true;
 }();
 if(cacheIndex>=0){
  architecturalQueryCache.drawableRoofs[size_t(slot)][size_t(cacheIndex)]=result?1:0;
  architecturalQueryCache.drawableRoofReady[size_t(slot)][size_t(cacheIndex)]=architecturalQueryCache.frameEpoch;
 }
 return result;
}
// v1.55: ownership is not the same as a successfully drawable assembly.
// A dominant footprint may be rejected by canDrawRoofAt (e.g. when a
// larger neighboring roof overlaps it). In that case its tiles need their
// ordinary local ceilings; otherwise the rejected footprint becomes a hole.
int drawnRoofFootprintForTile(const World& w,int x,int y){
 const int cacheIndex=architecturalQueryCache.index(w,x,y);
 if(cacheIndex>=0 && architecturalQueryCache.drawnRoofReady[size_t(cacheIndex)]==architecturalQueryCache.frameEpoch)
  return architecturalQueryCache.drawnRoofs[size_t(cacheIndex)];
 const int result=[&](){
 const int size=dominantRoofFootprint(w,x,y);
 if(size==0)return 0;
 const int radius=size/2;
 const int cx=(x/size)*size+radius;
 const int cy=(y/size)*size+radius;
 return canDrawRoofAt(w,cx,cy,size)?size:0;
 }();
 if(cacheIndex>=0){
  architecturalQueryCache.drawnRoofs[size_t(cacheIndex)]=result;
  architecturalQueryCache.drawnRoofReady[size_t(cacheIndex)]=architecturalQueryCache.frameEpoch;
 }
 return result;
}
void drawVaultedCeiling(const World& w,int x,int y,int palette,float light){
 if(outdoor(w,x,y)||spatialZone(w,x,y)!=1||w.rows[y][x]!='.')return;
 if(!indoorFootprintMask.clear(w,x,y,1))return;
 const unsigned seed=unsigned(x)*73856093u ^ unsigned(y)*19349663u ^ unsigned(palette)*83492791u;
 const int style=int((seed>>9)&3u);
 const float intensity=std::clamp(light,.25f,1.15f);
 glDisable(GL_TEXTURE_2D);
 // v1.17: continuous segmented pointed ribs, paired springers and a boss.
 // All parts remain decorative and above the playable collision volume.
 constexpr int segments=20;
 struct RibSegment {double t0,t1,lo,hi;float shade;};
 static const auto profile=[](){
  std::array<RibSegment,segments> result{};
  const auto ribHeight=[](double t){
   const double d=std::abs(2.0*t-1.0);
   return .846 + .108*(1.0-d*d)*(1.0-.16*d);
  };
  for(int i=0;i<segments;++i){
   const double t0=double(i)/segments,t1=double(i+1)/segments;
   const double h0=ribHeight(t0),h1=ribHeight(t1);
   const double mid=(t0+t1)*.5;
   result[i]={t0,t1,std::min(h0,h1)-.011,std::max(h0,h1)+.007,float(.72+.22*(1.-std::abs(2.*mid-1.)))};
  }
  return result;
 }();
 const bool ceilingProbe=geometryProbeMode()==2;
 // v2.455: batch all 91 decorative cuboids in one immediate-mode call.
 glBegin(GL_QUADS);
 for(int axis=0;axis<2;++axis){
  for(int band=0;band<2;++band){
   const double anchor=band==0?.145:.855;
   for(int i=0;i<segments;++i){
    const auto& [t0,t1,lo,hi,shade]=profile[i];
    if(ceilingProbe)glColor3f(1.f,0.f,0.f);
    else glColor3f(.48f*intensity*shade,.51f*intensity*shade,.56f*intensity*shade);
    if(axis==0)emitArchitecturalBox(x+t0,lo,y+anchor-.018,x+t1,hi,y+anchor+.018);
    else emitArchitecturalBox(x+anchor-.018,lo,y+t0,x+anchor+.018,hi,y+t1);
   }
   // Wider stone springers visibly transfer the ribs into their supports.
   glColor3f(.34f*intensity,.38f*intensity,.43f*intensity);
   if(axis==0){
    emitArchitecturalBox(x+.015,.838,y+anchor-.043,x+.085,.876,y+anchor+.043);
    emitArchitecturalBox(x+.915,.838,y+anchor-.043,x+.985,.876,y+anchor+.043);
   }else{
    emitArchitecturalBox(x+anchor-.043,.838,y+.015,x+anchor+.043,.876,y+.085);
    emitArchitecturalBox(x+anchor-.043,.838,y+.915,x+anchor+.043,.876,y+.985);
   }
  }
 }
 // Stepped octagonal-looking boss with an inset center, rather than a flat slab.
 glColor3f(.36f*intensity,.39f*intensity,.44f*intensity);
 emitArchitecturalBox(x+.415,.926,y+.415,x+.585,.950,y+.585);
 glColor3f(.68f*intensity,.61f*intensity,.47f*intensity);
 emitArchitecturalBox(x+.449,.940,y+.449,x+.551,.969,y+.551);
 glColor3f(.28f*intensity,.35f*intensity,.43f*intensity);
 emitArchitecturalBox(x+.477,.965,y+.477,x+.523,.973,y+.523);
 glEnd();
}
// v0.34: contiguous multi-cell roof trusses and recessed luminous keystones.
// Spans are anchored to 5x5 unobstructed indoor floor patches and are
// generated only once per patch, avoiding disconnected tile-by-tile clutter.
// The fixtures occupy the top 0.14 units and do not modify collision tiles.
void drawGrandRoofSpan(const World& w,int x,int y,int palette,float light){
 if(x<2||y<2||x+2>=w.width()||y+2>=w.height())return;
 if(x%5!=2||y%5!=2)return;
 if(!indoorFootprintMask.clear(w,x,y,2))return;
 const unsigned seed=fixtureHash(x/5,y/5,palette);
 const int style=int(seed%3u);
 const float brightness=std::clamp(light,.25f,1.15f);
 struct SpanSegment {double a,b,bottom,top;float shade;};
 static const auto profiles=[](){
  std::array<std::array<SpanSegment,20>,3> result{};
  for(int style=0;style<3;++style)for(int step=0;step<20;++step){
   const double a=-2.4+step*.24,b=a+.24;
   const auto elevation=[&](double t){
    const double n=std::abs(t)/2.4;
    return .855+.115*(style==0?1.-n*n:style==1?1.-n:std::sqrt(std::max(0.,1.-n*n)));
   };
   result[style][step]={a,b,std::min(elevation(a),elevation(b))-.018,
     std::max(elevation(a),elevation(b))+.012,float(.60+.30*(1.-std::abs((a+b)/4.8)))};
  }
  return result;
 }();
 glDisable(GL_TEXTURE_2D);
 // v2.456: one GL_QUADS submission for all cuboids in this roof assembly.
 glBegin(GL_QUADS);
 // Five-meter crossing rib pairs; the center rises toward the ceiling.
 for(int axis=0;axis<2;++axis){
  for(int lane=0;lane<2;++lane){
   const double fixed=lane==0?-1.7:1.7;
   for(int step=0;step<20;++step){
    const auto& [a,b,bottom,top,baseShade]=profiles[style][step];
    const float shade=brightness*baseShade;
    glColor3f(.46f*shade,.52f*shade,.60f*shade);
    if(axis==0)emitArchitecturalBox(x+.5+a,bottom,y+.5+fixed-.055,x+.5+b,top,y+.5+fixed+.055);
    else emitArchitecturalBox(x+.5+fixed-.055,bottom,y+.5+a,x+.5+fixed+.055,top,y+.5+b);
   }
  }
 }
 // Central lantern and corner bosses make the room composition legible.
 const float warm=(seed&8u)? .90f:.38f;
 glColor3f(warm*brightness,.65f*brightness,(1.12f-warm)*brightness);
 emitArchitecturalBox(x+.34,.915,y+.34,x+.66,.971,y+.66);
 for(int ox=-2;ox<=2;ox+=4)for(int oy=-2;oy<=2;oy+=4){
  glColor3f(.55f*brightness,.59f*brightness,.65f*brightness);
  emitArchitecturalBox(x+.5+ox-.12,.86,y+.5+oy-.12,x+.5+ox+.12,.96,y+.5+oy+.12);
 }
 glEnd();
}
// v0.35: a room-scale, seed-coherent overhead arcade with layered flying
// ribs and luminous coffers. It spans a seven-by-seven unobstructed indoor
// footprint, so it never bridges doors, solid cells, stairs, or open sky.
// The lowest point is 0.82 world units: no floor-level collision changes.
void drawMonumentalArcade(const World& w,int x,int y,int palette,float light){
 if(x<3||y<3||x+3>=w.width()||y+3>=w.height())return;
 if(x%7!=3||y%7!=3)return;
 if(!indoorFootprintMask.clear(w,x,y,3))return;
 const unsigned seed=fixtureHash(x/7,y/7,palette);
 const int profile=int(seed%4u);
 const float lit=std::clamp(light,.28f,1.12f);
 const double cx=x+.5,cy=y+.5;
 struct ArcadeSegment {double a,b,low,high;float shade;};
 static const auto profiles=[](){
  std::array<std::array<ArcadeSegment,28>,4> result{};
  for(int profile=0;profile<4;++profile)for(int segment=0;segment<28;++segment){
   const double a=-3.38+segment*(6.76/28.0);
   const double b=-3.38+(segment+1)*(6.76/28.0);
   const auto height=[&](double t){
    const double u=std::min(1.,std::abs(t)/3.38);
    const double curve=profile==0?1.-u*u:profile==1?1.-u:profile==2?std::sqrt(std::max(0.,1.-u*u)):std::pow(1.-u,1.6);
    return .825+.137*curve;
   };
   const double low=std::min(height(a),height(b))-.014;
   const double high=std::max(height(a),height(b))+.012;
   result[profile][segment]={a,b,low,high,float(.54+.32*(1.-std::abs((a+b)/6.76)))};
  }
  return result;
 }();
 glDisable(GL_TEXTURE_2D);
 // v2.456: one GL_QUADS submission for all cuboids in this roof assembly.
 glBegin(GL_QUADS);
 // Four parallel flying ribs in each axis create a monumental overhead nave.
 for(int axis=0;axis<2;++axis)for(int lane=-1;lane<=1;lane+=2){
  const double offset=lane*2.38;
  for(int segment=0;segment<28;++segment){
   const auto& [a,b,low,high,baseShade]=profiles[profile][segment];
   const float shade=lit*baseShade;
   glColor3f(.51f*shade,.56f*shade,.63f*shade);
   if(axis==0)emitArchitecturalBox(cx+a,low,cy+offset-.085,cx+b,high,cy+offset+.085);
   else emitArchitecturalBox(cx+offset-.085,low,cy+a,cx+offset+.085,high,cy+b);
  }
 }
 // Seven coffered ceiling lanterns, with a consistent district accent.
 const bool amber=(seed&16u)!=0;
 for(int i=-2;i<=2;++i){
  const float pulse=lit*(i==0?1.0f:.72f);
  glColor3f((amber?.90f:.29f)*pulse,(amber?.58f:.74f)*pulse,(amber?.28f:1.0f)*pulse);
  emitArchitecturalBox(cx+i*1.08-.14,.929,cy-.14,cx+i*1.08+.14,.974,cy+.14);
 }
 // Layered capitals at the rib intersections; no freestanding obstacles.
 for(int ix=-1;ix<=1;ix+=2)for(int iy=-1;iy<=1;iy+=2){
  glColor3f(.42f*lit,.47f*lit,.54f*lit);
  emitArchitecturalBox(cx+ix*2.38-.22,.84,cy+iy*2.38-.22,cx+ix*2.38+.22,.90,cy+iy*2.38+.22);
  glColor3f(.61f*lit,.63f*lit,.66f*lit);
  emitArchitecturalBox(cx+ix*2.38-.15,.90,cy+iy*2.38-.15,cx+ix*2.38+.15,.966,cy+iy*2.38+.15);
 }
 glEnd();
}
// v0.36: nine-cell ceremonial roof lattice with projecting 3D coffers.
// Entire 9x9 footprint must be traversable, roofed, flat and unmodified.
void drawGrandNaveRoof(const World& w,int x,int y,int palette,float light){
 if(x<4||y<4||x+4>=w.width()||y+4>=w.height())return;
 if(x%9!=4||y%9!=4)return;
 if(!indoorFootprintMask.clear(w,x,y,4))return;
 const unsigned seed=fixtureHash(x/9,y/9,palette);
 const float l=std::clamp(light,.24f,1.10f);
 const bool warm=(seed&1u)!=0;
 glDisable(GL_TEXTURE_2D);
 // v2.456: one GL_QUADS submission for all cuboids in this roof assembly.
 glBegin(GL_QUADS);
 // Heavy orthogonal trusses and five recessed light coffers.
 for(int axis=0;axis<2;++axis)for(int lane=-1;lane<=1;++lane){
  const double fixed=lane*2.65;
  const float tint=l*float(.72+.08*(lane+1));
  glColor3f(.44f*tint,.49f*tint,.57f*tint);
  if(axis==0)emitArchitecturalBox(x-3.95,.865,y+.5+fixed-.10,x+4.95,.934,y+.5+fixed+.10);
  else emitArchitecturalBox(x+.5+fixed-.10,.865,y-3.95,x+.5+fixed+.10,.934,y+4.95);
 }
 for(int i=-2;i<=2;++i){
  const double xx=x+.5+i*1.52;
  glColor3f((warm?.89f:.32f)*l,(warm?.60f:.77f)*l,(warm?.29f:1.f)*l);
  emitArchitecturalBox(xx-.22,.936,y+.28,xx+.22,.976,y+.72);
  glColor3f(.31f*l,.37f*l,.45f*l);
  emitArchitecturalBox(xx-.31,.902,y+.20,xx+.31,.935,y+.80);
 }
 glEnd();
}
// v0.43: monumental 9x9 overhead cathedral lattice. Unlike per-tile
// ornamentation, the whole chamber shares one seeded structural composition.
// This is visual overhead geometry only; collision and doors remain unchanged.
void drawMonumentalCathedral(const World& w,int x,int y,int palette,float light){
 if(x<4||y<4||x+4>=w.width()||y+4>=w.height())return;
 if(x%9!=4||y%9!=4)return;
 if(!indoorFootprintMask.clear(w,x,y,4))return;
 const unsigned seed=fixtureHash(x/9,y/9,palette);
 const int design=int((seed>>5)%4u);
 const float brightness=std::clamp(light,.25f,1.1f);
 const double cx=x+.5,cy=y+.5;
 // v1.38: shared material family for the entire cathedral assembly.
 // Stone stays neutral; amber/cyan are reserved for light, not masonry.
 // The family is deterministic per chamber and does not affect gameplay.
 const int stoneFamily=int((seed>>12)&3u);
 const float stoneWarm=stoneFamily==0?.065f:stoneFamily==1?-.025f:stoneFamily==2?.025f:0.f;
 const float stoneCool=stoneFamily==1?.075f:stoneFamily==2?.035f:stoneFamily==3?.055f:0.f;
 // v1.61: deterministic, chamber-local ashlar color variation.
 // A fixed seeded sequence gives successive stone pieces subtle differences
 // without time-dependent shimmer or changing their geometry. The same
 // chamber and palette always produce the same material sequence.
 unsigned stoneSequence=seed ^ 0x9e3779b9u;
 float stoneR=.5f,stoneG=.5f,stoneB=.5f;
 bool boxEmissive=false;
 const auto stoneColor=[&](float shade,float edge=0.f){
  boxEmissive=false;
  stoneSequence^=stoneSequence<<13;
  stoneSequence^=stoneSequence>>17;
  stoneSequence^=stoneSequence<<5;
  const float grain=.955f+.09f*float(stoneSequence&1023u)/1023.f;
  const float surface=shade*grain;
  const float r=std::clamp(surface*(.67f+stoneWarm+edge),0.f,1.f);
  const float g=std::clamp(surface*(.68f+.30f*stoneWarm+.25f*stoneCool+edge),0.f,1.f);
  const float b=std::clamp(surface*(.72f+stoneCool+edge),0.f,1.f);
  stoneR=r;stoneG=g;stoneB=b;
  glColor3f(r,g,b);
 };
 // v1.62: six-face stone shading for actual volume and directional depth.
 // Unlike uniform cuboids, top surfaces catch light while undersides and
 // opposing faces are darker. Color is restored for adjacent geometry.
 // Keep boxes, oriented buttress beams and diagonal vault ribs in a single
 // ordered quad stream. Only color/vertex commands occur while it is open;
 // flush before primitive, texture, culling or other draw-state changes.
 // Emitting directly also avoids a deferred box queue and GL color queries.
 bool stoneBatchOpen=false;
 const auto beginStoneBatch=[&](){
  if(!stoneBatchOpen){glBegin(GL_QUADS);stoneBatchOpen=true;}
 };
 const auto flushStoneBatch=[&](){
  if(stoneBatchOpen){glEnd();stoneBatchOpen=false;}
 };
 const auto stoneBox=[&](double x0,double y0,double z0,double x1,double y1,double z1){
  beginStoneBatch();
  const auto shade=[&](float k){
   // Luminous glass retains its color on the underside seen from the nave.
   if(boxEmissive)k=.90f+.10f*k;
   glColor3f(std::clamp(stoneR*k,0.f,1.f),
   std::clamp(stoneG*k,0.f,1.f),std::clamp(stoneB*k,0.f,1.f));};
  shade(.76f);vertex(x0,y0,z0);vertex(x1,y0,z0);vertex(x1,y1,z0);vertex(x0,y1,z0);
  shade(.88f);vertex(x1,y0,z1);vertex(x0,y0,z1);vertex(x0,y1,z1);vertex(x1,y1,z1);
  shade(.81f);vertex(x0,y0,z1);vertex(x0,y0,z0);vertex(x0,y1,z0);vertex(x0,y1,z1);
  shade(.95f);vertex(x1,y0,z0);vertex(x1,y0,z1);vertex(x1,y1,z1);vertex(x1,y1,z0);
  shade(1.08f);vertex(x0,y1,z0);vertex(x1,y1,z0);vertex(x1,y1,z1);vertex(x0,y1,z1);
  shade(.49f);vertex(x0,y0,z1);vertex(x1,y0,z1);vertex(x1,y0,z0);vertex(x0,y0,z0);
  glColor3f(stoneR,stoneG,stoneB);
 };
 // v1.63: explicit tint bridge for non-stone geometry. v1.62's
 // stoneBox emits per-face glColor calls using cached stoneR/G/B, so a
 // preceding bare glColor3f did NOT affect glass, lanterns, or arcade trim.
 // setBoxTint updates the cached face-shading base and current GL color.
 const auto setBoxTint=[&](float red,float green,float blue,bool emissive=false){
  boxEmissive=emissive;
  stoneR=std::clamp(red,0.f,1.f);
  stoneG=std::clamp(green,0.f,1.f);
  stoneB=std::clamp(blue,0.f,1.f);
  glColor3f(stoneR,stoneG,stoneB);
 };
 // v1.64: localized stained-glass color bounce on adjacent masonry.
 // This is deterministic baked-style vertex tint, not a dynamic light.
 // Preserve the existing seeded ashlar grain and six-face stone shading.
 const auto windowLitStone=[&](float shade,bool amber,float strength){
  stoneColor(shade);
  const float k=std::clamp(strength,0.f,.35f);
  const float warmR=.91f,warmG=.48f,warmB=.16f;
  const float coolR=.20f,coolG=.63f,coolB=.94f;
  const float r=amber?warmR:coolR;
  const float g=amber?warmG:coolG;
  const float b=amber?warmB:coolB;
  setBoxTint(stoneR*(1.f-k)+r*brightness*k,
             stoneG*(1.f-k)+g*brightness*k,
             stoneB*(1.f-k)+b*brightness*k);
 };
 glDisable(GL_TEXTURE_2D);
 // v1.29: remove the four long, low orthogonal box trusses. They cut
 // across the vaulted surface and appear as giant floating grey beams when
 // viewed from below. The segmented vault ribs below retain structure.
 // v1.31: a unified perimeter bearing frame for the 9x9 nave.
 // Each span shares the exact chamber coordinate system with the arcade,
 // pilasters and roof ribs. The frame stays above player clearance and
 // terminates inside the eligible 9x9 footprint (no neighboring roofs).
 // Continuous stringcourses establish a visible wall-to-roof load path.
 for(int side=0;side<4;++side){
  const bool alongX=side<2;
  const double fixed=(side%2==0?-3.86:3.86);
  for(int segment=0;segment<18;++segment){
   const double a=-4.10+8.20*double(segment)/18.;
   const double b=-4.10+8.20*double(segment+1)/18.;
   const float joint=brightness*float(.88+.035*((segment+design)%4));
   stoneColor(.58f*joint);
   if(alongX)stoneBox(cx+a,.867,cy+fixed-.105,cx+b,.922,cy+fixed+.105);
   else stoneBox(cx+fixed-.105,.867,cy+a,cx+fixed+.105,.922,cy+b);
   // Thin lower moulding reads as a continuous bearing surface.
   stoneColor(.72f*joint,.015f);
   if(alongX)stoneBox(cx+a,.855,cy+fixed-.135,cx+b,.872,cy+fixed+.135);
   else stoneBox(cx+fixed-.135,.855,cy+a,cx+fixed+.135,.872,cy+b);
  }
 }
 // Four corner junction stones tie both orthogonal stringcourses together.
 for(int sx=-1;sx<=1;sx+=2)for(int sy=-1;sy<=1;sy+=2){
  stoneColor(.72f*brightness);
  stoneBox(cx+sx*3.86-.17,.845,cy+sy*3.86-.17,
                   cx+sx*3.86+.17,.936,cy+sy*3.86+.17);
 }
 // v2.394: the earlier v1.52 corner towers already own the four roof
 // corners. Avoid placing another overlapping pinnacle at those anchors.
 // Instead, articulate each intermediate bay with a recessed stone lantern,
 // a contrasting cornice, four corner posts and a raised central crest.
 // These features are anchored to the existing bearing rail and remain above
 // the nave's walkable/portal envelope. Profiles vary deterministically.
 for(int side=0;side<4;++side){
  const bool alongX=side<2;
  const double fixed=(side%2==0?-3.86:3.86);
  for(int bay=-1;bay<=1;++bay){
   const double along=bay*2.35;
   const double px=cx+(alongX?along:fixed);
   const double pz=cy+(alongX?fixed:along);
   const int motif=(design+side*3+bay+12)%3;
   const double crown=.065+.018*motif;
   stoneColor(.54f*brightness);
   stoneBox(px-.145,.918,pz-.145,px+.145,.962,pz+.145);
   stoneColor(.83f*brightness,.014f);
   stoneBox(px-.160,.959,pz-.160,px+.160,.976,pz+.160);
   // Four narrow attached supports create a visible open recess between
   // the lower and upper cornices instead of a solid rectangular spike.
   for(int dx=-1;dx<=1;dx+=2)for(int dz=-1;dz<=1;dz+=2){
    stoneColor(.67f*brightness);
    stoneBox(px+dx*.094-.021,.973,pz+dz*.094-.021,
             px+dx*.094+.021,1.035,pz+dz*.094+.021);
   }
   stoneColor(.78f*brightness,.010f);
   stoneBox(px-.130,1.031,pz-.130,px+.130,1.049,pz+.130);
   stoneColor(.58f*brightness);
   stoneBox(px-.068,1.047,pz-.068,px+.068,1.075+crown*.35,pz+.068);
   stoneColor(.86f*brightness,.012f);
   stoneBox(px-.038,1.073+crown*.35,pz-.038,
            px+.038,1.073+crown,pz+.038);
  }
 }
 // v2.418: facade ownership repair. Removed the obsolete v2.395
 // duplicate clerestory pass. Its broad horizontal hoods and stepped
 // crowns overlapped the newer pointed v2.401/v2.414/v2.415 tracery,
 // producing rectangular silhouettes and z-fighting. The newer pass
 // below is the sole owner of these upper-window details.
 // v2.413: directional stone prism. An axis-aligned bounding box around
 // a diagonal beam produces a visually oversized rectangular slab. Build
 // the six actual beam faces along its path, retaining per-face stone shade.
 // v2.416: a true 3D orthonormal beam frame. The former XZ-only
 // perpendicular skipped every vertical segment (zero horizontal length)
 // and gave steep ribs an incorrectly shaped cross-section.
 const auto stoneBeam=[&](double x0,double y0,double z0,
                           double x1,double y1,double z1,double halfWidth,double halfHeight){
  const double dx=x1-x0,dy=y1-y0,dz=z1-z0;
  const double len=std::sqrt(dx*dx+dy*dy+dz*dz);
  if(len<.000001)return;
  const double ux=dx/len,uy=dy/len,uz=dz/len;
  // Choose a stable reference that cannot be parallel to the beam.
  const bool vertical=std::abs(uy)>.90;
  const double ax=vertical?1.0:0.0,ay=vertical?0.0:1.0,az=0.0;
  double px=ay*uz-az*uy,py=az*ux-ax*uz,pz=ax*uy-ay*ux;
  const double plen=std::sqrt(px*px+py*py+pz*pz);
  if(plen<.000001)return;
  px/=plen;py/=plen;pz/=plen;
  const double qx=uy*pz-uz*py,qy=uz*px-ux*pz,qz=ux*py-uy*px;
  const auto corner=[&](double x,double y,double z,int side,int top){
   vertex(x+side*px*halfWidth+top*qx*halfHeight,
          y+side*py*halfWidth+top*qy*halfHeight,
          z+side*pz*halfWidth+top*qz*halfHeight);
  };
  const auto faceShade=[&](float shade){glColor3f(
   std::clamp(stoneR*shade,0.f,1.f),std::clamp(stoneG*shade,0.f,1.f),
   std::clamp(stoneB*shade,0.f,1.f));};
  beginStoneBatch();
  faceShade(1.08f);corner(x0,y0,z0,-1,1);corner(x0,y0,z0,1,1);corner(x1,y1,z1,1,1);corner(x1,y1,z1,-1,1);
  faceShade(.49f);corner(x0,y0,z0,1,-1);corner(x0,y0,z0,-1,-1);corner(x1,y1,z1,-1,-1);corner(x1,y1,z1,1,-1);
  faceShade(.81f);corner(x0,y0,z0,-1,-1);corner(x0,y0,z0,-1,1);corner(x1,y1,z1,-1,1);corner(x1,y1,z1,-1,-1);
  faceShade(.95f);corner(x0,y0,z0,1,1);corner(x0,y0,z0,1,-1);corner(x1,y1,z1,1,-1);corner(x1,y1,z1,1,1);
  faceShade(.76f);corner(x0,y0,z0,1,-1);corner(x0,y0,z0,1,1);corner(x0,y0,z0,-1,1);corner(x0,y0,z0,-1,-1);
  faceShade(.88f);corner(x1,y1,z1,-1,-1);corner(x1,y1,z1,-1,1);corner(x1,y1,z1,1,1);corner(x1,y1,z1,1,-1);
  glColor3f(stoneR,stoneG,stoneB);
 };
 // v2.398: single-pass flying buttress composition.
 // One owner emits each arch, rose and terminal pier. Former v2.396 and
 // v2.397 passes overlapped, wasting geometry and causing depth fighting.
 for(int side=0;side<4;++side){
  const bool alongX=side<2;
  const double sign=(side%2==0?-1.0:1.0);
  const double fixed=sign*3.86;
  for(int bay=-1;bay<=1;++bay){
   const double along=bay*2.35;
   const float tone=brightness*float(.88+.035*((design+side+bay+12)%4));
   // v2.417: continuous open rose boss. The earlier eight square
   // voussoirs appeared as detached blocks rather than an open ring.
   for(int section=0;section<16;++section){
    const double a0=section*(2.0*3.141592653589793/16.0);
    const double a1=(section+1)*(2.0*3.141592653589793/16.0);
    const double u0=along+std::cos(a0)*.155,u1=along+std::cos(a1)*.155;
    const double y0=.902+std::sin(a0)*.061,y1=.902+std::sin(a1)*.061;
    stoneColor((section%2?.81f:.67f)*tone,.012f);
    if(alongX)stoneBeam(cx+u0,y0,cy+fixed,cx+u1,y1,cy+fixed,.016,.018);
    else stoneBeam(cx+fixed,y0,cy+u0,cx+fixed,y1,cy+u1,.016,.018);
   }
   // v2.417: directional, tapered flying arches. Segment endpoints
   // overlap slightly to avoid both floating blocks and huge AABB slabs.
   for(int step=0;step<24;++step){
    const double t0=step/24.0,t1=(step+1)/24.0;
    const double radial0=fixed+sign*(.09+.57*t0);
    const double radial1=fixed+sign*(.09+.57*t1);
    const double y0=.845-.115*t0+.032*std::sin(t0*3.141592653589793);
    const double y1=.845-.115*t1+.032*std::sin(t1*3.141592653589793);
    const double thickness=.032+.012*t0;
    stoneColor((.70f+.045f*((step/3)%3))*tone,.008f);
    if(alongX)stoneBeam(cx+along,y0,cy+radial0,cx+along,y1,cy+radial1,.065,thickness);
    else stoneBeam(cx+radial0,y0,cy+along,cx+radial1,y1,cy+along,.065,thickness);
   }
   // v2.417: wall-to-arch load path. A narrow stepped pilaster connects
   // each flying arch to the wall rather than leaving its inner end floating.
   const double pierDepth=fixed-sign*.020;
   stoneColor(.53f*tone,.008f);
   if(alongX){
    stoneBox(cx+along-.054,.615,cy+pierDepth-.046,
             cx+along+.054,.830,cy+pierDepth+.046);
    stoneColor(.80f*tone,.008f);
    stoneBox(cx+along-.080,.818,cy+pierDepth-.060,
             cx+along+.080,.848,cy+pierDepth+.060);
   }else{
    stoneBox(cx+pierDepth-.046,.615,cy+along-.054,
             cx+pierDepth+.046,.830,cy+along+.054);
    stoneColor(.80f*tone,.008f);
    stoneBox(cx+pierDepth-.060,.818,cy+along-.080,
             cx+pierDepth+.060,.848,cy+along+.080);
   }
   const double terminal=fixed+sign*.66;
   stoneColor(.56f*tone);
   if(alongX){
    stoneBox(cx+along-.075,.622,cy+terminal-.08,cx+along+.075,.767,cy+terminal+.08);
    stoneColor(.85f*tone,.012f);
    stoneBox(cx+along-.105,.767,cy+terminal-.11,cx+along+.105,.790,cy+terminal+.11);
    stoneColor(.69f*tone);
    stoneBox(cx+along-.035,.790,cy+terminal-.04,cx+along+.035,.846,cy+terminal+.04);
   }else{
    stoneBox(cx+terminal-.08,.622,cy+along-.075,cx+terminal+.08,.767,cy+along+.075);
    stoneColor(.85f*tone,.012f);
    stoneBox(cx+terminal-.11,.767,cy+along-.105,cx+terminal+.11,.790,cy+along+.105);
    stoneColor(.69f*tone);
    stoneBox(cx+terminal-.04,.790,cy+along-.035,cx+terminal+.04,.846,cy+along+.035);
   }
  }
 }
 // v2.400: roof crest ownership and graduated transept profile.
 // Emit one center crossing, not two intersecting copies. Leave corners
 // to the existing v1.52 pinnacles rather than building on top of them.
 for(int axis=0;axis<2;++axis){
  for(int crest=-3;crest<=3;++crest){
   if(axis==1 && crest==0)continue; // crossing belongs to the first axis
   const double run=crest*1.05;
   const double taper=1.0-.10*std::abs(crest);
   const float shade=brightness*float(.79+.025*((design+crest+12)%5));
   const double top=1.025+.055*taper;
   const double bx=cx+(axis==0?run:0.0);
   const double bz=cy+(axis==1?run:0.0);
   stoneColor(.58f*shade);
   stoneBox(bx-.095,top-.055,bz-.095,bx+.095,top-.023,bz+.095);
   stoneColor(.77f*shade,.01f);
   stoneBox(bx-.065,top-.023,bz-.065,bx+.065,top+.012,bz+.065);
   for(int tier=0;tier<4;++tier){
    const double half=.056-.010*tier;
    const double low=top+.012+.026*tier;
    stoneColor((.72f+.04f*(tier%2))*shade);
    stoneBox(bx-half,low,bz-half,bx+half,low+.028,bz+half);
   }
  }
 }
 // v2.418: sloped gable shoulders replace the five isolated
 // rectangular steps per side. Two pitched rails connect each shoulder
 // directly to the nave crest without hiding the window openings.
 for(int side=0;side<4;++side){
  const bool alongX=side<2;
  const double sign=(side%2==0?-1.0:1.0);
  const float tone=brightness*float(.68+.03*((design+side)%4));
  for(int flank=-1;flank<=1;flank+=2){
   const double lateral=flank*.26;
   stoneColor(tone,.01f);
   if(alongX)stoneBeam(cx+lateral,.965,cy+sign*2.48,
                        cx+lateral*.52,.824,cy+sign*3.42,.027,.021);
   else stoneBeam(cx+sign*2.48,.965,cy+lateral,
                  cx+sign*3.42,.824,cy+lateral*.52,.027,.021);
  }
 }
 // v2.401: paired open tracery screens and tiered gable relief.
 // Each side owns three upper bays; no full-width opaque wall is emitted.
 // The vertical mullions and transoms are intentionally separated to
 // leave a recognizable open lancet silhouette between stone members.
 for(int side=0;side<4;++side){
  const bool alongX=side<2;
  const double sign=(side%2==0?-1.0:1.0);
  const double fixed=sign*3.73;
  for(int bay=-1;bay<=1;++bay){
   const double center=bay*2.35;
   const float tone=brightness*float(.74+.025*((design+side+bay+9)%5));
   // v2.406: vary the paired lancet spacing by cathedral design and bay.
   // The companion shadow reveals and glazing use the same spacing formula,
   // avoiding detached frames or duplicate glass on procedural variants.
   const double lancetSpread=.158+.011*((design+side+bay+12)%4);
   // Two narrow lancets per bay, framed by stepped jambs.
   for(int lancet=-1;lancet<=1;lancet+=2){
    const double along=center+lancet*lancetSpread;
    for(int post=-1;post<=1;post+=2){
     const double at=along+post*.078;
     stoneColor((post<0?.58f:.78f)*tone,.012f);
     if(alongX)stoneBox(cx+at-.014,.708,cy+fixed-.027,
                         cx+at+.014,.818,cy+fixed+.027);
     else stoneBox(cx+fixed-.027,.708,cy+at-.014,
                   cx+fixed+.027,.818,cy+at+.014);
    }
    // v2.414: genuinely pointed arch: two continuous sloping
    // voussoir runs instead of five flat, rectangular blocks.
    for(int flank=-1;flank<=1;flank+=2){
     const double foot=along+flank*.082;
     const double crown=along;
     stoneColor(.76f*tone,.012f);
     if(alongX)stoneBeam(cx+foot,.818,cy+fixed,
                          cx+crown,.871,cy+fixed,.013,.012);
     else stoneBeam(cx+fixed,.818,cy+foot,
                    cx+fixed,.871,cy+crown,.013,.012);
    }
   }
   // Shadow-recessed sill below each paired opening.
   stoneColor(.50f*tone);
   if(alongX)stoneBox(cx+center-.32,.695,cy+fixed-.033,
                       cx+center+.32,.706,cy+fixed+.033);
   else stoneBox(cx+fixed-.033,.695,cy+center-.32,
                 cx+fixed+.033,.706,cy+center+.32);
   // Raised crest between the lancets, kept narrow to avoid roof slabs.
   for(int tier=0;tier<3;++tier){
    const double half=.041-.010*tier;
    const double y=.852+.021*tier;
    stoneColor((.66f+.07f*tier)*tone,.012f);
    if(alongX)stoneBox(cx+center-half,y,cy+fixed-.036,
                        cx+center+half,y+.024,cy+fixed+.036);
    else stoneBox(cx+fixed-.036,y,cy+center-half,
                  cx+fixed+.036,y+.024,cy+center+half);
   }
  }
 }
 // v2.402: recessed paired tracery, with v2.405 open-center reveals.
 // Recessed shadow reveals give the pale mullions visible contrast;
 // these are small upper-wall panels, not doorway-blocking wall slabs.
 for(int side=0;side<4;++side){
  const bool alongX=side<2;
  const double sign=(side%2==0?-1.0:1.0);
  const double fixed=sign*3.73;
  const double recess=fixed-sign*.032;
  for(int bay=-1;bay<=1;++bay){
   const double center=bay*2.35;
   const float shade=brightness*float(.46+.025*((design+bay+side+12)%4));
   const double lancetSpread=.158+.011*((design+side+bay+12)%4);
   for(int lancet=-1;lancet<=1;lancet+=2){
    const double along=center+lancet*lancetSpread;
    // v2.405: retain the lancet's open center. The former solid inset
    // backplate filled the window with opaque masonry. A recessed, thin
    // three-sided reveal gives shadow depth without blocking sightlines.
    stoneColor(.38f*shade);
    for(int edge=-1;edge<=1;edge+=2){
     const double offset=along+edge*.055;
     if(alongX)stoneBox(cx+offset-.006,.722,cy+recess-.007,
                         cx+offset+.006,.803,cy+recess+.007);
     else stoneBox(cx+recess-.007,.722,cy+offset-.006,
                   cx+recess+.007,.803,cy+offset+.006);
    }
    if(alongX)stoneBox(cx+along-.060,.722,cy+recess-.007,
                        cx+along+.060,.729,cy+recess+.007);
    else stoneBox(cx+recess-.007,.722,cy+along-.060,
                  cx+recess+.007,.729,cy+along+.060);
    // Two transoms and a central mullion form slender sub-lights. Reuse
    // the three existing bars rather than adding another geometry pass.
    for(int bar=0;bar<3;++bar){
     const double y=.745+.023*bar;
     stoneColor((.74f+.045f*bar)*shade,.008f);
     if(bar==1){
      if(alongX)stoneBox(cx+along-.004,.729,cy+fixed-.018,
                          cx+along+.004,.826,cy+fixed+.018);
      else stoneBox(cx+fixed-.018,.729,cy+along-.004,
                    cx+fixed+.018,.826,cy+along+.004);
      continue;
     }
     if(alongX)stoneBox(cx+along-.058,y-.003,cy+fixed-.018,
                         cx+along+.058,y+.003,cy+fixed+.018);
     else stoneBox(cx+fixed-.018,y-.003,cy+along-.058,
                   cx+fixed+.018,y+.003,cy+along+.058);
    }
   }
   // v2.415: paired pitched hood moulds follow the pointed lancets.
   // The old full-width horizontal lintel visually squared off both arches.
   // Each thin stone run follows its own window crown and leaves the gap open.
   const double hoodSpread=.158+.011*((design+side+bay+12)%4);
   for(int lancet=-1;lancet<=1;lancet+=2){
    const double u=center+lancet*hoodSpread;
    for(int flank=-1;flank<=1;flank+=2){
     stoneColor(.77f*shade,.015f);
     if(alongX)stoneBeam(cx+u+flank*.100,.820,cy+fixed-sign*.012,
                          cx+u,.889,cy+fixed-sign*.012,.014,.009);
     else stoneBeam(cx+fixed-sign*.012,.820,cy+u+flank*.100,
                    cx+fixed-sign*.012,.889,cy+u,.014,.009);
    }
   }
  }
 }
 // v2.403: open gable tracery over the paired clerestory bays.
 // A pointed, tiered crown and radial rose stones are deliberately
 // separate from the glazing backplates, with no full opaque infill.
 for(int side=0;side<4;++side){
  const bool alongX=side<2;
  const double sign=(side%2==0?-1.0:1.0);
  const double fixed=sign*3.73;
  for(int bay=-1;bay<=1;++bay){
   const double center=bay*2.35;
   const float tone=brightness*float(.66+.035*((design+side+bay+12)%4));
   // v2.414: continuous sloping gable profiles, with no staircase
   // of rectangular protrusions obscuring the lancet silhouettes.
   for(int flank=-1;flank<=1;flank+=2){
    stoneColor(.74f*tone,.012f);
    if(alongX)stoneBeam(cx+center+flank*.33,.885,cy+fixed,
                         cx+center+flank*.03,1.000,cy+fixed,.025,.015);
    else stoneBeam(cx+fixed,.885,cy+center+flank*.33,
                   cx+fixed,1.000,cy+center+flank*.03,.025,.015);
   }
   // v2.415: connected open rose tracery, rather than eight floating
   // square stones. A 12-sided rim and eight radial spokes share vertices.
   const double roseRadius=.071+.005*((design+side+bay+12)%4);
   const double roseY=.934;
   const double roseDepth=fixed-sign*.009;
   for(int section=0;section<12;++section){
    const double a0=section*(2.0*PI/12.0);
    const double a1=(section+1)*(2.0*PI/12.0);
    const double u0=center+std::cos(a0)*roseRadius;
    const double u1=center+std::cos(a1)*roseRadius;
    const double y0=roseY+std::sin(a0)*roseRadius*.46;
    const double y1=roseY+std::sin(a1)*roseRadius*.46;
    stoneColor((.72f+.025f*(section%3))*tone,.012f);
    if(alongX)stoneBeam(cx+u0,y0,cy+roseDepth,
                         cx+u1,y1,cy+roseDepth,.008,.007);
    else stoneBeam(cx+roseDepth,y0,cy+u0,
                   cx+roseDepth,y1,cy+u1,.008,.007);
   }
   for(int spoke=0;spoke<8;++spoke){
    const double angle=spoke*(2.0*PI/8.0);
    const double u=center+std::cos(angle)*roseRadius;
    const double y=roseY+std::sin(angle)*roseRadius*.46;
    stoneColor(.68f*tone,.012f);
    if(alongX)stoneBeam(cx+center,roseY,cy+roseDepth,
                         cx+u,y,cy+roseDepth,.005,.005);
    else stoneBeam(cx+roseDepth,roseY,cy+center,
                   cx+roseDepth,y,cy+u,.005,.005);
   }
   // v2.416: keep the gable opening unobstructed; the former
   // full-width horizontal shadow band visually flattened its arch.
  }
 }
 // v2.411: continuous structural load path from exterior bearing seats
 // through roof ribs to the crossing lantern. The geometry remains open.
 // v2.410: segmented, slender diagonal roof ribs. Earlier diagonal
 // AABB spans connected distant endpoints with wide rectangular slabs,
 // visually blocking the cathedral. Short overlapping runs keep the rib
 // continuous while preserving the open roof silhouette.
 for(int quadrantX=-1;quadrantX<=1;quadrantX+=2)
 for(int quadrantZ=-1;quadrantZ<=1;quadrantZ+=2){
  for(int arm=0;arm<2;++arm){
   for(int segment=0;segment<32;++segment){
    const double t0=double(segment)/32.0;
    const double t1=double(segment+1)/32.0;
    const double reach0=.34+2.31*(1.0-t0);
    const double reach1=.34+2.31*(1.0-t1);
    const double x0=cx+quadrantX*(arm==0?reach0:reach0*.48);
    const double x1=cx+quadrantX*(arm==0?reach1:reach1*.48);
    const double z0=cy+quadrantZ*(arm==0?reach0*.48:reach0);
    const double z1=cy+quadrantZ*(arm==0?reach1*.48:reach1);
    const double y0=.958+.205*t0+.016*std::sin(t0*3.141592653589793);
    const double y1=.958+.205*t1+.016*std::sin(t1*3.141592653589793);
    const double width=.024+.008*(1.0-t0);
    const float shade=brightness*float(.63+.025*((design+arm+segment/4)%4));
    stoneColor(shade,.008f);
    stoneBeam(x0,y0,z0,x1,y1,z1,width,.018);
   }
  }
 }
 // v2.411: slender exterior bearing seats and roof-edge ties.
 // Previous ribs began in empty space (reach 2.65) without an attachment.
 // Each seat connects to a perimeter support at reach 3.70, but remains
 // above the walkable zone and uses narrow, non-occluding stone members.
 for(int quadrantX=-1;quadrantX<=1;quadrantX+=2)
 for(int quadrantZ=-1;quadrantZ<=1;quadrantZ+=2){
  for(int arm=0;arm<2;++arm){
   const double outerX=cx+quadrantX*(arm==0?2.65:2.65*.48);
   const double outerZ=cy+quadrantZ*(arm==0?2.65*.48:2.65);
   const double supportX=cx+quadrantX*(arm==0?3.70:3.70*.48);
   const double supportZ=cy+quadrantZ*(arm==0?3.70*.48:3.70);
   for(int segment=0;segment<12;++segment){
    const double t0=double(segment)/12.0,t1=double(segment+1)/12.0;
    const double x0=outerX+(supportX-outerX)*t0;
    const double x1=outerX+(supportX-outerX)*t1;
    const double z0=outerZ+(supportZ-outerZ)*t0;
    const double z1=outerZ+(supportZ-outerZ)*t1;
    // Raise the outer bearing end to match the buttress crown zone.
    const double y0=.958-.072*t0,y1=.958-.072*t1;
    const double w=.031;
    stoneColor(brightness*float(.60+.04*((design+arm+segment/3)%3)),.008f);
    stoneBeam(x0,y0,z0,x1,y1,z1,w,.020);
   }
   // v2.412: an articulated bearing pier anchors each roof-edge tie.
   // Vertical masonry directly touches the tie endpoint and its cap.
   stoneColor(.52f*brightness,.008f);
   stoneBox(supportX-.048,.785,supportZ-.048,
            supportX+.048,.886,supportZ+.048);
   stoneColor(.70f*brightness,.008f);
   stoneBox(supportX-.078,.866,supportZ-.078,
            supportX+.078,.900,supportZ+.078);
   stoneColor(.78f*brightness,.008f);
   stoneBox(supportX-.060,.900,supportZ-.060,
            supportX+.060,.916,supportZ+.060);
  }
 }
 // v2.411: connect the eight inner rib endpoints to the lantern shafts.
 // Short stepped links leave the crossing open instead of forming a slab.
 for(int qx=-1;qx<=1;qx+=2)for(int qz=-1;qz<=1;qz+=2){
  for(int arm=0;arm<2;++arm){
   const double endX=cx+qx*(arm==0?.34:.34*.48);
   const double endZ=cy+qz*(arm==0?.34*.48:.34);
   const double shaftX=cx+qx*.18,shaftZ=cy+qz*.18;
   for(int segment=0;segment<4;++segment){
    const double t0=double(segment)/4.0,t1=double(segment+1)/4.0;
    const double x0=endX+(shaftX-endX)*t0,x1=endX+(shaftX-endX)*t1;
    const double z0=endZ+(shaftZ-endZ)*t0,z1=endZ+(shaftZ-endZ)*t1;
    const double y0=1.163-.015*t0,y1=1.163-.015*t1;
    stoneColor(.67f*brightness,.008f);
    stoneBeam(x0,y0,z0,x1,y1,z1,.020,.017);
   }
  }
 }
 // A tiered, open crossing lantern provides a distinctive skyline marker.
 // Four freestanding shafts support a narrow crown; the center stays open.
 for(int sx=-1;sx<=1;sx+=2)for(int sz=-1;sz<=1;sz+=2){
  const double x=cx+sx*.18,z=cy+sz*.18;
  stoneColor(.58f*brightness);
  stoneBox(x-.027,1.13,z-.027,x+.027,1.34,z+.027);
  stoneColor(.83f*brightness,.01f);
  stoneBox(x-.043,1.34,z-.043,x+.043,1.365,z+.043);
 }
 // v2.409: first crown rests directly on shaft capitals at y=1.365.
 // Upper rails graduate inward to create a readable open stone lantern.
 for(int tier=0;tier<4;++tier){
  const double half=.22-.036*tier;
  const double low=1.365+.034*tier;
  const float shade=brightness*float(.68+.045*(tier%2));
  stoneColor(shade,.01f);
  // Four narrow perimeter rails, not a solid ceiling plate.
  stoneBox(cx-half,low,cy-half,cx+half,low+.020,cy-half+.029);
  stoneBox(cx-half,low,cy+half-.029,cx+half,low+.020,cy+half);
  stoneBox(cx-half,low,cy-half,cx-half+.029,low+.020,cy+half);
  stoneBox(cx+half-.029,low,cy-half,cx+half,low+.020,cy+half);
  if(tier<3){
   // Four corner posts carry each next tier, avoiding floating rail stacks.
   for(int sx=-1;sx<=1;sx+=2)for(int sz=-1;sz<=1;sz+=2){
    const double nextHalf=half-.036;
    const double x0=cx+sx*(half-.023),z0=cy+sz*(half-.023);
    const double x1=cx+sx*(nextHalf-.023),z1=cy+sz*(nextHalf-.023);
    stoneColor(.57f*shade);
    stoneBox(std::min(x0,x1)-.019,low+.020,std::min(z0,z1)-.019,
             std::max(x0,x1)+.019,low+.054,std::max(z0,z1)+.019);
   }
  }
 }
 // v2.412: lantern finial and open crown. Narrow stepped stonework
 // extends the crossing silhouette without covering the roof with a slab.
 for(int qx=-1;qx<=1;qx+=2)for(int qz=-1;qz<=1;qz+=2){
  const double x=cx+qx*.070,z=cy+qz*.070;
  stoneColor(.62f*brightness,.008f);
  stoneBox(x-.012,1.475,z-.012,x+.012,1.565,z+.012);
  stoneColor(.83f*brightness,.008f);
  stoneBox(x-.022,1.565,z-.022,x+.022,1.581,z+.022);
 }
 stoneColor(.80f*brightness,.008f);
 stoneBox(cx-.043,1.580,cy-.043,cx+.043,1.600,cy+.043);
 stoneColor(.69f*brightness,.008f);
 stoneBox(cx-.021,1.600,cy-.021,cx+.021,1.664,cy+.021);
 // v1.39: monumental perimeter composition. Repeated wall-attached
 // buttress bays give the nine-cell nave a consistent load-bearing rhythm.
 // Their coordinates are derived from the SAME cx/cy and bearing-frame
 // offsets as the vaulted roof, rather than from independently seeded props.
 // All pieces are confined to the roof zone (y >= .64), so the navigable
 // ground floor, doorways, and collision model are untouched.
 constexpr double kButtressOffset=3.86;
 constexpr double kBayPitch=2.35;
 for(int side=0;side<4;++side){
  const bool alongX=side<2;
  const double outward=(side%2==0?-kButtressOffset:kButtressOffset);
  for(int bay=-1;bay<=1;++bay){
   const double position=bay*kBayPitch;
   const float variance=brightness*float(.89+.035*((bay+design+4)%3));
   // Wall-attached vertical shaft; intentionally no freestanding columns.
   stoneColor(.57f*variance);
   if(alongX)
    stoneBox(cx+position-.115,.645,cy+outward-.105,
                     cx+position+.115,.863,cy+outward+.105);
   else
    stoneBox(cx+outward-.105,.645,cy+position-.115,
                     cx+outward+.105,.863,cy+position+.115);
   // Wide impost shelf ties the shaft directly into the perimeter frame.
   stoneColor(.75f*variance,.012f);
   if(alongX)
    stoneBox(cx+position-.19,.842,cy+outward-.15,
                     cx+position+.19,.885,cy+outward+.15);
   else
    stoneBox(cx+outward-.15,.842,cy+position-.19,
                     cx+outward+.15,.885,cy+position+.19);
   // v1.67: stepped corbel transition joins each wall pilaster to its
   // upper bearing course. All tiers overlap the shaft/impost and stay
   // inside the chamber perimeter, avoiding disconnected floating blocks.
   // The tiers shrink toward the vault, making the load path legible.
   for(int tier=0;tier<3;++tier){
    const double halfSpan=.175-.027*tier;
    const double halfDepth=.14-.018*tier;
    const double low=.881+.016*tier;
    const double high=low+.019;
    stoneColor((.67f-.045f*tier)*variance,.008f);
    if(alongX)
     stoneBox(cx+position-halfSpan,low,cy+outward-halfDepth,
              cx+position+halfSpan,high,cy+outward+halfDepth);
    else
     stoneBox(cx+outward-halfDepth,low,cy+position-halfSpan,
              cx+outward+halfDepth,high,cy+position+halfSpan);
   }
   // v1.68: cap the corbel with a short central fin instead of burying
   // the fin inside all three stone tiers (coplanar faces caused z-fighting).
   // The fin starts at the top tier's upper surface, retaining contact.
   stoneColor(.49f*variance);
   const double inward=(outward<0?.16:-.16);
   constexpr double kCorbelFinBase=.932;
   if(alongX)
    stoneBox(cx+position-.055,kCorbelFinBase,cy+outward+inward-.06,
                     cx+position+.055,.973,cy+outward+inward+.06);
   else
    stoneBox(cx+outward+inward-.06,kCorbelFinBase,cy+position-.055,
                     cx+outward+inward+.06,.973,cy+position+.055);
  }
 }
 // v1.52: chamber-scale corner pinnacles create a recognizable roofline.
 // Four masonry towers grow directly out of the existing corner junctions.
 // Each has a continuous shaft, projecting cornice, tapered tiered crown,
 // and a small finial; all are above the navigable room and remain inside
 // the 9x9 eligible footprint. One seeded tower profile per chamber avoids
 // random unconnected pieces and gives cathedral chambers distinct silhouettes.
 const int pinnacleProfile=int((seed>>19)&3u);
 const double towerInset=.16;
 const double shaftHalf=.17;
 const double towerBase=.925;
 const double towerShoulder=1.12+.055*pinnacleProfile;
 const int crownTiers=5+pinnacleProfile;
 for(int sx=-1;sx<=1;sx+=2)for(int sy=-1;sy<=1;sy+=2){
  const double px=cx+sx*(3.86-towerInset);
  const double py=cy+sy*(3.86-towerInset);
  const float variance=brightness*float(.92+.025*((sx+sy+design+8)%3));
  // Foot and shaft overlap the perimeter junction: no unsupported tower.
  stoneColor(.53f*variance);
  stoneBox(px-.23,.90,py-.23,px+.23,.965,py+.23);
  stoneColor(.62f*variance);
  stoneBox(px-shaftHalf,.945,py-shaftHalf,
                   px+shaftHalf,towerShoulder,py+shaftHalf);
  stoneColor(.78f*variance,.015f);
  stoneBox(px-.235,towerShoulder-.027,py-.235,
                   px+.235,towerShoulder+.014,py+.235);
  for(int tier=0;tier<crownTiers;++tier){
   const double t0=double(tier)/crownTiers;
   const double t1=double(tier+1)/crownTiers;
   const double half=.19*(1.-t0)+.027;
   const double nextHalf=.19*(1.-t1)+.027;
   const double h0=towerShoulder+.015+.047*tier;
   const double h1=h0+.049;
   // A stepped narrowing pyramid: each tier rests on the preceding tier.
   stoneColor(float((.60+.075*(tier%2))*variance));
   stoneBox(px-half,h0,py-half,px+half,h1,py+half);
   // Recessed cap marks the transition to the next smaller tier.
   stoneColor(.43f*variance);
   stoneBox(px-nextHalf,h1-.006,py-nextHalf,
                    px+nextHalf,h1+.006,py+nextHalf);
  }
  const double top=towerShoulder+.015+.047*crownTiers;
  stoneColor(.78f*variance);
  stoneBox(px-.034,top,py-.034,px+.034,top+.085,py+.034);
 }
 // v1.47: coordinated Gothic clerestory on the bearing-frame perimeter.
 // Recessed lancet bays align with buttress pitch; no collision changes.
 constexpr double kLancetWall=3.86;
 for(int side=0;side<4;++side){
  const bool alongX=side<2;
  const double fixed=(side%2==0?-kLancetWall:kLancetWall);
  const double inset=fixed<0?.16:-.16;
  for(int bay=-1;bay<=1;++bay){
   const double center=bay*kBayPitch;
   const bool amber=((bay+side+design)&1)==0;
   const float glow=brightness*(amber?.90f:.82f);
   // v1.65: shared clerestory wash ties the three individual lancets into
   // one illuminated bay. Two thin strips sit on the *interior* face of
   // the bearing wall; brightness tapers away from the glass. This is
   // baked-style colored masonry, not a new light or collision surface.
   // The strips are deliberately shallow to avoid obscuring the lancets.
   for(int wash=0;wash<2;++wash){
    const double inward=(fixed<0?1.:-1.);
    const double depth=fixed+inset+inward*(.065+.025*wash);
    const float falloff=wash==0?.16f:.075f;
    windowLitStone((wash==0?.49f:.34f)*brightness,amber,falloff);
    const double low=wash==0?.740:.705;
    const double high=wash==0?.754:.717;
    if(alongX)stoneBox(cx+center-.78,low,cy+depth-.007,cx+center+.78,high,cy+depth+.007);
    else stoneBox(cx+depth-.007,low,cy+center-.78,cx+depth+.007,high,cy+center+.78);
   }
   for(int pane=-1;pane<=1;++pane){
    const double at=center+pane*.48, depth=fixed+inset;
    // v1.66: deep, dark stone reveal behind each lancet. This is a
    // shallow wall inset, not an opening through the collision wall.
    // Recess surfaces are placed OUTWARD from the glass plane, so they
    // cannot cover the amber/cyan pane when viewed from inside the nave.
    const double outward=fixed<0?-1.:1.;
    const double recessDepth=depth+outward*.067;
    stoneColor(.19f*brightness);
    if(alongX)stoneBox(cx+at-.164,.763,cy+recessDepth-.009,
                       cx+at+.164,.843,cy+recessDepth+.009);
    else stoneBox(cx+recessDepth-.009,.763,cy+at-.164,
                  cx+recessDepth+.009,.843,cy+at+.164);
    // Twin recessed jamb shadows and a shadowed head establish the
    // depth of the window cutout without extending into player space.
    stoneColor(.27f*brightness);
    for(int jamb=-1;jamb<=1;jamb+=2){
     const double lateral=at+jamb*.157;
     if(alongX)stoneBox(cx+lateral-.012,.766,cy+recessDepth-.018,
                        cx+lateral+.012,.843,cy+depth-.025);
     else stoneBox(cx+recessDepth-.018,.766,cy+lateral-.012,
                   cx+depth-.025,.843,cy+lateral+.012);
    }
    stoneColor(.24f*brightness);
    if(alongX)stoneBox(cx+at-.17,.838,cy+recessDepth-.018,
                       cx+at+.17,.846,cy+depth-.025);
    else stoneBox(cx+recessDepth-.018,.838,cy+at-.17,
                  cx+depth-.025,.846,cy+at+.17);
    windowLitStone(.22f*brightness,amber,.12f);
    if(alongX)stoneBox(cx+at-.145,.770,cy+depth-.015,cx+at+.145,.828,cy+depth+.015);
    else stoneBox(cx+depth-.015,.770,cy+at-.145,cx+depth+.015,.828,cy+at+.145);
    if(amber)setBoxTint(.72f*glow,.34f*glow,.075f*glow);
    else setBoxTint(.085f*glow,.48f*glow,.71f*glow);
    if(alongX)stoneBox(cx+at-.103,.782,cy+depth-.019,cx+at+.103,.817,cy+depth+.019);
    else stoneBox(cx+depth-.019,.782,cy+at-.103,cx+depth+.019,.817,cy+at+.103);
    // Ten slope-matched voussoirs replace ten stair-step boxes. Keep the
    // same six-face primitive budget and shallow wall-owned depth. Small
    // joints stop short of the jamb and apex, where the bearing must meet.
    for(int half=-1;half<=1;half+=2)for(int step=0;step<5;++step){
     const double t0=(double(step)+(step? .035:0.))/5.;
     const double t1=(double(step+1)-(step<4? .035:0.))/5.;
     const auto a=cathedral::lancetPoint(.115,.821,.028,half,t0);
     const auto b=cathedral::lancetPoint(.115,.821,.028,half,t1);
     const unsigned grain=fixtureHash(design+side*17+bay*7,pane*13+half*5+step,palette);
     windowLitStone(float(.69+.012*(grain&7u))*brightness,amber,.19f);
     if(alongX)stoneBeam(cx+at+a.x,a.z,cy+depth,cx+at+b.x,b.z,cy+depth,.027,.006);
     else stoneBeam(cx+depth,a.z,cy+at+a.x,cx+depth,b.z,cy+at+b.x,.027,.006);
    }
    windowLitStone(.69f*brightness,amber,.28f);
    if(alongX)stoneBox(cx+at-.18,.758,cy+depth-.05,cx+at+.18,.773,cy+depth+.05);
    else stoneBox(cx+depth-.05,.758,cy+at-.18,cx+depth+.05,.773,cy+at+.18);
   }
  }
 }
 // v1.49: relocate arcade crowns below clerestory glazing to reduce overlaps.
 // v1.48: monumental pointed arcade rhythm, built as a single
 // perimeter composition. These are high wall RELIEF arches, not floating
 // beams or new collision geometry. Their springers align with the three
 // structural bays on each side; all geometry stays above y=.64.
 // Stone voussoirs are segmented to read as separate masonry blocks.
 constexpr int kArcadeSegments=12;
 for(int side=0;side<4;++side){
  const bool alongX=side<2;
  const double wall=(side%2==0?-3.86:3.86);
  const double inside=wall+(wall<0?.235:-.235);
  for(int bay=-1;bay<=1;++bay){
   const double mid=bay*kBayPitch;
   const float bayShade=brightness*float(.91+.025*((bay+side+design+6)%3));
   // v1.50: recessed masonry backing gives the arch a visible shadow field.
   // The infill sits behind the voussoirs and stops below the glass sill;
   // it is wall relief, never a freestanding obstruction.
   stoneColor(.245f*bayShade);
   if(alongX)stoneBox(cx+mid-1.09,.648,cy+inside-.025,
                              cx+mid+1.09,.742,cy+inside+.025);
   else stoneBox(cx+inside-.025,.648,cy+mid-1.09,
                         cx+inside+.025,.742,cy+mid+1.09);
   // Offset stone courses break up the large flat backing into blocks.
   // The thin dark bands remain in the same recess plane as the infill.
   for(int course=0;course<3;++course){
    const double y0=.658+course*.026;
    stoneColor(.32f*bayShade);
    for(int block=0;block<5;++block){
     const double shift=(course%2)*.19;
     const double a=mid-1.02+block*.41+shift;
     const double b=std::min(a+.375,mid+1.04);
     if(a>=b)continue;
     // Independent course/block grain avoids identical stripes on opposite
     // walls. Color variation costs no additional faces or draw batches.
     const unsigned grain=fixtureHash(design+side*17+bay*7,course*11+block,palette);
     const float tint=float(.88+.02*(grain&7u));
     stoneColor(.35f*bayShade*tint);
     if(alongX)stoneBox(cx+a,y0,cy+inside-.029,
                                cx+b,y0+.018,cy+inside+.029);
     else stoneBox(cx+inside-.029,y0,cy+a,
                           cx+inside+.029,y0+.018,cy+b);
    }
   }
   // v1.51: layered stone spandrels physically bridge the recessed
   // masonry and the lower edge of the clerestory. Alternating joints and
   // stepped profiles make the arcade a continuous wall rather than a
   // collection of isolated floating arcs. All elements are wall relief.
   for(int course=0;course<2;++course){
    const double y0=.747+course*.016;
    const double y1=y0+.013;
    const double depth=inside+(inside<0?.012:-.012);
    for(int block=0;block<9;++block){
     const double shift=(course&1)? .115:0.;
     const double a=std::max(mid-1.09,mid-1.09+block*.245+shift);
     const double b=std::min(mid+1.09,a+.224);
     if(b<=a)continue;
     const unsigned grain=fixtureHash(int((x+bay*7+block)*13),
                                      int((y+side*11+course)*17),palette);
     const float grainShade=float(.91+.025*int(grain&7u));
     stoneColor(.41f*bayShade*grainShade);
     if(alongX)stoneBox(cx+a,y0,cy+depth-.022,
                                cx+b,y1,cy+depth+.022);
     else stoneBox(cx+depth-.022,y0,cy+a,
                           cx+depth+.022,y1,cy+b);
    }
   }
   // Continuous stepped drip ledge under the lancet sills. It is narrow
   // enough to leave the inset glass and pointed arch crowns unobstructed.
   stoneColor(.61f*bayShade);
   if(alongX)stoneBox(cx+mid-1.09,.775,cy+inside-.030,
                              cx+mid+1.09,.783,cy+inside+.030);
   else stoneBox(cx+inside-.030,.775,cy+mid-1.09,
                         cx+inside+.030,.783,cy+mid+1.09);
   // Paired engaged piers transfer the arch onto the same wall plane.
   for(int sidePier=-1;sidePier<=1;sidePier+=2){
    const double at=mid+sidePier*.96;
    stoneColor(.56f*bayShade);
    if(alongX)stoneBox(cx+at-.085,.645,cy+inside-.075,
                               cx+at+.085,.686,cy+inside+.075);
    else stoneBox(cx+inside-.075,.645,cy+at-.085,
                          cx+inside+.075,.686,cy+at+.085);
    stoneColor(.75f*bayShade,.015f);
    if(alongX)stoneBox(cx+at-.135,.681,cy+inside-.10,
                               cx+at+.135,.698,cy+inside+.10);
    else stoneBox(cx+inside-.10,.681,cy+at-.135,
                          cx+inside+.10,.698,cy+at+.135);
   }
   // Two rising arcs converge at a pointed Gothic apex. At the springing
   // the masonry is low and wide; at the apex it is narrow and high.
   for(int half=-1;half<=1;half+=2){
    for(int segment=0;segment<kArcadeSegments;++segment){
     const double t0=double(segment)/kArcadeSegments;
     const double t1=double(segment+1)/kArcadeSegments;
     const double a=mid+half*(.96*(1.-t0));
     const double b=mid+half*(.96*(1.-t1));
     const double low=std::min(a,b),high=std::max(a,b);
     const double h0=.675+.075*(2.*t0-t0*t0);
     const double h1=.675+.075*(2.*t1-t1*t1);
     const double bottom=std::min(h0,h1)-.006;
     const double top=std::max(h0,h1)+.013;
     stoneColor(float((.61+.065*((segment+bay+design+16)%4)/3.)*bayShade));
     if(alongX)stoneBox(cx+low-.009,bottom,cy+inside-.063,
                                cx+high+.009,top,cy+inside+.063);
     else stoneBox(cx+inside-.063,bottom,cy+low-.009,
                           cx+inside+.063,top,cy+high+.009);
    }
   }
   // A prominent keystone conceals the apex seam and completes the arch.
   stoneColor(.83f*bayShade,.02f);
   if(alongX)stoneBox(cx+mid-.065,.735,cy+inside-.084,
                              cx+mid+.065,.758,cy+inside+.084);
   else stoneBox(cx+inside-.084,.735,cy+mid-.065,
                         cx+inside+.084,.758,cy+mid+.065);
  }
 }
 // v1.32: continuous chamber-scale vault soffit. Previous versions drew
 // only isolated box ribs, leaving dark voids between structural members.
 // The infill is a tessellated, shallow four-sided vault: every quad shares
 // its boundary vertices with adjacent quads, avoiding T-junction cracks.
 // Keep the infill BEHIND the lower rib faces (.72-.84), and inside the
 // perimeter bearing frame. No collision surfaces are introduced.
 constexpr int kVaultTiles=36;
 // v1.69: the old 3.79 half-span left a 0.71-unit uncovered strip
 // at each edge of the nine-cell room. Fill to the actual chamber
 // boundary, with a tiny inset to avoid crossing into adjacent rooms.
 const double vaultHalf=4.5; // v2.58.9: seal 9x9 chamber perimeter; old 4.475 left a 0.025-unit edge gap
 auto vaultHeight=[](double u,double v){
  const double edge=std::max(std::abs(u),std::abs(v));
  return .807 + .042*edge*edge;
 };
 flushStoneBatch();
 const GLboolean cullingWasEnabled=glIsEnabled(GL_CULL_FACE);
 glDisable(GL_CULL_FACE); // soffit visible regardless of roof winding
 // v1.42: calculate the 37x37 shared vertex lattice once, instead of
 // evaluating four light sources independently for every quad corner.
 // This reduces vault illumination evaluations from 5,184 to 1,369 per
 // chamber while preserving identical vertex coordinates and colors.
 struct VaultSample { float r,g,b; double x,y,z; };
 VaultSample vaultSamples[kVaultTiles+1][kVaultTiles+1];
 // The normalized vault lattice is independent of chamber, camera and palette.
 struct VaultLightBasis { double u,v,base,even,odd; };
 static const auto lightBasis=[](){
  std::array<std::array<VaultLightBasis,kVaultTiles+1>,kVaultTiles+1> result{};
  constexpr double lightPositions[4][2]={{-.76,-.76},{.76,-.76},{-.76,.76},{.76,.76}};
  for(int iy=0;iy<=kVaultTiles;++iy)for(int ix=0;ix<=kVaultTiles;++ix){
   const double u=-1.+2.*ix/kVaultTiles,v=-1.+2.*iy/kVaultTiles;
   const double crown=1.-std::max(std::abs(u),std::abs(v));
   const double directional=.82+.18*(.5+.5*(-.6*u+.4*v));
   auto& b=result[iy][ix];b.u=u;b.v=v;b.base=(.56+.26*crown)*directional;
   for(int lamp=0;lamp<4;++lamp){
    const double du=u-lightPositions[lamp][0],dv=v-lightPositions[lamp][1];
    const double falloff=1./(1.+8.*(du*du+dv*dv));
    if((lamp&1)==0)b.even+=falloff;else b.odd+=falloff;
   }
  }
  return result;
 }();
 for(int iy=0;iy<=kVaultTiles;++iy)for(int ix=0;ix<=kVaultTiles;++ix){
  const auto& b=lightBasis[iy][ix];
  const double u=b.u,v=b.v,base=b.base;
  const double warm=(seed&1u)?b.odd:b.even,cool=(seed&1u)?b.even:b.odd;
  VaultSample& sample=vaultSamples[iy][ix];
  sample.r=brightness*float(std::clamp((.67+stoneWarm)*base+.13*warm+.025*cool,0.,1.));
  sample.g=brightness*float(std::clamp((.68+.30*stoneWarm+.25*stoneCool)*base+.085*warm+.075*cool,0.,1.));
  sample.b=brightness*float(std::clamp((.72+stoneCool)*base+.025*warm+.15*cool,0.,1.));
  sample.x=cx+u*vaultHalf;sample.y=vaultHeight(u,v);sample.z=cy+v*vaultHalf;
 }
 // Renderer mode is fixed for the process; avoid environment lookups per vault.
 static const bool indexedVaultEnabled=[](){
  const char* indexedVault=std::getenv("RETRO_FPS_INDEXED_VAULT");
  return indexedVault&&std::strcmp(indexedVault,"1")==0;
 }();
 if(indexedVaultEnabled){
 // Submit indexed triangles from the existing unique vertex lattice.
 // Client arrays are supported by the existing OpenGL 2.1 compatibility context.
 static_assert((kVaultTiles+1)*(kVaultTiles+1)<=65536);
 static const auto indices=[](){
  std::array<GLushort,kVaultTiles*kVaultTiles*6> result{};
  size_t n=0;
  for(int iy=0;iy<kVaultTiles;++iy)for(int ix=0;ix<kVaultTiles;++ix){
   const auto a=GLushort(iy*(kVaultTiles+1)+ix);
   const auto b=GLushort(a+1),c=GLushort(a+kVaultTiles+2),d=GLushort(a+kVaultTiles+1);
   result[n++]=a;result[n++]=b;result[n++]=c;
   result[n++]=a;result[n++]=c;result[n++]=d;
  }
  return result;
 }();
 struct VaultArrayVertex {double x,y,z;float r,g,b;};
 std::array<VaultArrayVertex,(kVaultTiles+1)*(kVaultTiles+1)> vertices{};
 for(int iy=0;iy<=kVaultTiles;++iy)for(int ix=0;ix<=kVaultTiles;++ix){
  const auto& p=vaultSamples[iy][ix];
  vertices[iy*(kVaultTiles+1)+ix]={p.x,p.y,-p.z,p.r,p.g,p.b};
 }
 flushStoneBatch();
 glPushClientAttrib(GL_CLIENT_VERTEX_ARRAY_BIT);
 glDisableClientState(GL_NORMAL_ARRAY);
 glDisableClientState(GL_TEXTURE_COORD_ARRAY);
 glDisableClientState(GL_INDEX_ARRAY);
 glDisableClientState(GL_EDGE_FLAG_ARRAY);
 glEnableClientState(GL_VERTEX_ARRAY);
 glEnableClientState(GL_COLOR_ARRAY);
 glVertexPointer(3,GL_DOUBLE,sizeof(VaultArrayVertex),&vertices[0].x);
 glColorPointer(3,GL_FLOAT,sizeof(VaultArrayVertex),&vertices[0].r);
 glDrawElements(GL_TRIANGLES,GLsizei(indices.size()),GL_UNSIGNED_SHORT,indices.data());
 glPopClientAttrib();
 // Array draws leave current color unspecified; match the last legacy vertex.
 const auto& last=vaultSamples[kVaultTiles][kVaultTiles-1];
 glColor3f(last.r,last.g,last.b);
 }else{
  flushStoneBatch();glBegin(GL_TRIANGLES);
  const auto emit=[&](int ix,int iy){
   const auto& p=vaultSamples[iy][ix];
   glColor3f(p.r,p.g,p.b);vertex(p.x,p.y,p.z);
  };
  for(int iy=0;iy<kVaultTiles;++iy)for(int ix=0;ix<kVaultTiles;++ix){
   emit(ix,iy);emit(ix+1,iy);emit(ix+1,iy+1);
   emit(ix,iy);emit(ix+1,iy+1);emit(ix,iy+1);
  }
  glEnd();
 }
 // v2.225: one authoritative triangle-mesh height query for both
 // decorative mortar and primary load-bearing ribs. The roof is made of
 // triangles, so analytic or bilinear sampling can float above its facets.
 const auto cathedralRoofMeshHeight=[&](double u,double v){
  const double fx=std::clamp((u+1.)*.5*kVaultTiles,0.,double(kVaultTiles));
  const double fz=std::clamp((v+1.)*.5*kVaultTiles,0.,double(kVaultTiles));
  const int ix=std::min(int(fx),kVaultTiles-1);
  const int iz=std::min(int(fz),kVaultTiles-1);
  // v2.226: boundary coordinates are sampled from the final mesh cell.
  // Keep fractional coordinates inside that cell even at +/-1 endpoints.
  const double tx=std::clamp(fx-ix,0.,1.);
  const double tz=std::clamp(fz-iz,0.,1.);
  const double h00=vaultSamples[iz][ix].y;
  const double h10=vaultSamples[iz][ix+1].y;
  const double h01=vaultSamples[iz+1][ix].y;
  const double h11=vaultSamples[iz+1][ix+1].y;
  // Sample the exact rendered triangle; protect downstream decorative
  // geometry if a malformed source sample ever reaches this path.
  const double interpolated=tx>=tz
   ?h00+(h10-h00)*tx+(h11-h10)*tz
   :h00+(h11-h01)*tx+(h01-h00)*tz;
  return std::isfinite(interpolated)?interpolated:h00;
 };
 // v1.34: chamber-scale ashlar coursing follows the *same* height field as
 // the continuous vault. A small downward bias prevents depth fighting.
 // Lines are decorative and have no collision or world-generation effects.
 // Both directions share the exact vaultHeight() coordinates, so no floating
 // horizontal masonry grid is introduced above the curved soffit.
 constexpr int kStoneCourses=12;
 constexpr int kCourseSegments=48;
 glLineWidth(1.0f);
 flushStoneBatch();glBegin(GL_LINES);
 for(int course=0;course<=kStoneCourses;++course){
  const double fixed=-1.+2.*course/kStoneCourses;
  for(int segment=0;segment<kCourseSegments;++segment){
   const double a=-1.+2.*segment/kCourseSegments;
   const double b=-1.+2.*(segment+1)/kCourseSegments;
   const float mortar=brightness*float(.22+.025*((course+design)%3));
   glColor3f(.35f*mortar,.39f*mortar,.44f*mortar);
   vertex(cx+a*vaultHalf,cathedralRoofMeshHeight(a,fixed)-.0015,cy+fixed*vaultHalf);
   vertex(cx+b*vaultHalf,cathedralRoofMeshHeight(b,fixed)-.0015,cy+fixed*vaultHalf);
   vertex(cx+fixed*vaultHalf,cathedralRoofMeshHeight(fixed,a)-.0015,cy+a*vaultHalf);
   vertex(cx+fixed*vaultHalf,cathedralRoofMeshHeight(fixed,b)-.0015,cy+b*vaultHalf);
  }
 }
 glEnd();
 if(cullingWasEnabled)glEnable(GL_CULL_FACE);
 // v1.73: continuous perimeter bearing returns connect the expanded
 // nine-cell soffit to the existing clerestory bearing walls (at 3.86).
 // These overlapping courses conceal the exposed 0.6-unit roof-to-wall
 // strip while remaining above the stained-glass window heads.
 constexpr double kBearingWall=3.86;
 constexpr double kBearingEdge=4.445;
 for(int side=0;side<4;++side){
  const bool alongX=side<2;
  const double sign=(side&1)?1.:-1.;
  for(int course=0;course<3;++course){
   // Avoid Windows SDK near/far macros (MSVC C2513/C2059).
   const double innerBearing=kBearingWall-.018*course;
   const double outerBearing=kBearingEdge-.038*course;
   // v1.74: all bearing courses sit on the room-facing side of the
   // soffit (positive Y is down). The old first course straddled the
   // vault at Y=.849, creating coplanar/intersecting roof surfaces.
   const double y0=.855+.023*course;
   const double y1=y0+.020;
   stoneColor(brightness*(.43f+.075f*course));
   const double lo=sign<0?-outerBearing:innerBearing;
   const double hi=sign<0?-innerBearing:outerBearing;
   if(alongX)stoneBox(cx-vaultHalf,y0,cy+lo,
                      cx+vaultHalf,y1,cy+hi);
   else stoneBox(cx+lo,y0,cy-vaultHalf,
                 cx+hi,y1,cy+vaultHalf);
  }
 }
 // Vault ribs are tied to the same soffit height function. Their top
 // overlaps the vault slightly and their underside projects into the room.
 // Decorative only: no collision or gameplay changes.
 // v1.70: ribs follow the actual tessellated vault instead of using
 // a disconnected fixed-height parabola. Positive Y is down in this
 // renderer: the rib begins just inside the soffit and projects below it.
 constexpr double kRibInset=.004;
 constexpr double kRibProjection=.046;
 constexpr double kRibCrownRelief=.018; // v2.202: stronger crown profile, tapering toward perimeter bearings
 // v1.69: one coherent rib direction per chamber, not two orthogonal
 // beam sets crossing at ceiling height. The wall arcade still supplies
 // perpendicular architectural articulation.
 // v2.200: a complete orthogonal Gothic rib lattice. Both directions share
 // the same vault-height field, so cross ribs meet without floating beams.
 // All ribs remain decorative overhead and do not modify collision meshes.
 for(int axis=0;axis<2;++axis)for(int lane=-1;lane<=1;++lane){
  const double fixed=lane*2.40;
  // v1.19: smaller segments and a continuous parabolic crown instead of
  // eight conspicuous straight steps. Roof-only decorative geometry.
  constexpr int kRibSegments=48; // v2.201: shorter segments reduce visible stepping along curved vaults
  for(int segment=0;segment<kRibSegments;++segment){
   // v1.71: carry each rib to the vault's perimeter bearing zone.
   // Previously the ribs stopped at +/-3.75, 0.725 units before the
   // soffit edge, making the ribs appear suspended near their supports.
   constexpr double kRibReach=4.42;
   const double a=-kRibReach+2.*kRibReach*segment/kRibSegments;
   const double b=-kRibReach+2.*kRibReach*(segment+1)/kRibSegments;
   // stoneBox is flat while the soffit curves. Fit both height bounds
   // across the footprint in upward-positive vertex coordinates, retaining
   // visible relief below it and positive roof overlap above it.
   // v2.221: fit the complete rib footprint, not just its centerline.
   // The vault bends across the width of the rib as well as its length.
   // Sampling both shoulders prevents the outer corners cutting into the
   // ceiling at cross-vault intersections and near perimeter bearings.
   const double crownFactor=std::max(0.,1.-std::abs((a+b)*.5)/kRibReach);
   const double halfWidth=.052+.012*crownFactor;
   // v2.223: use the same bilinear surface as the tessellated roof mesh.
   // The old analytic height could disagree with the rendered 36x36 roof
   // lattice between vertices, causing exposed seams or embedded ribs.
   // Each stone samples its complete footprint against the *actual* mesh.
   const auto roofMeshHeight=[&](double along,double shoulder){
    return cathedralRoofMeshHeight(axis==0?along/vaultHalf:shoulder/vaultHalf,
                                   axis==0?shoulder/vaultHalf:along/vaultHalf);
   };
   double roofLow=std::numeric_limits<double>::infinity();
   double roofHigh=-std::numeric_limits<double>::infinity();
   bool validFootprint=true;
   for(int sample=0;sample<=8;++sample){
    const double along=a+(b-a)*double(sample)/8.;
    for(int side=-1;side<=1;++side){
     const double shoulder=fixed+side*halfWidth;
     const double surface=roofMeshHeight(along,shoulder);
     if(!std::isfinite(surface)){validFootprint=false;break;}
     roofLow=std::min(roofLow,surface);
     roofHigh=std::max(roofHigh,surface);
    }
    if(!validFootprint)break;
   }
   if(!validFootprint || !std::isfinite(roofLow) || !std::isfinite(roofHigh))continue;
   // A rib's profile rises toward the crown without changing the collision mesh.
   // The relief is bounded and computed from the actual segment midpoint.
   const double projection=kRibProjection+kRibCrownRelief*crownFactor;
   const auto extent=cathedral::roofRibExtent(roofLow,roofHigh,projection);
   const double h=extent.low;
   stoneColor(brightness*(.65f+.045f*(segment%2)));
   if(axis==0)stoneBox(cx+a,h,cy+fixed-halfWidth,cx+b,extent.high,cy+fixed+halfWidth);
   else stoneBox(cx+fixed-halfWidth,h,cy+a,cx+fixed+halfWidth,extent.high,cy+b);
   // Recessed central keel runs along the underside; stop short of the
   // segment ends to leave the individual dressed-stone joints readable.
   const double jointInset=std::min(.012,(b-a)*.18);
   stoneColor(brightness*(.47f+.035f*(segment%3)));
   if(axis==0)stoneBox(cx+a+jointInset,h-.009,cy+fixed-.018,
                       cx+b-jointInset,h+.002,cy+fixed+.018);
   else stoneBox(cx+fixed-.018,h-.009,cy+a+jointInset,
                 cx+fixed+.018,h+.002,cy+b-jointInset);
  }
 }
 // v2.204: oriented stone prism, not an axis-aligned bounding box.
 // The old diagonal members filled the entire square between endpoints,
 // producing broad slabs rather than narrow ribs at oblique angles.
 const auto stoneDiagonalRib=[&](double x0,double z0,double x1,double z1,
                                double top0,double top1,double thickness,double halfWidth){
  const double dx=x1-x0,dz=z1-z0;
  const double len=std::hypot(dx,dz);
  if(len<1e-6 || thickness<=0. || halfWidth<=0.)return;
  const double ox=-dz/len*halfWidth,oz=dx/len*halfWidth;
  const double ax=x0+ox,az=z0+oz,bx=x0-ox,bz=z0-oz;
  const double cx1=x1+ox,cz1=z1+oz,dx1=x1-ox,dz1=z1-oz;
  const auto shade=[&](float k){glColor3f(std::clamp(stoneR*k,0.f,1.f),
   std::clamp(stoneG*k,0.f,1.f),std::clamp(stoneB*k,0.f,1.f));};
  beginStoneBatch();
  shade(.54f);vertex(ax,top0,az);vertex(cx1,top1,cz1);vertex(dx1,top1,dz1);vertex(bx,top0,bz);
  shade(1.08f);vertex(bx,top0+thickness,bz);vertex(dx1,top1+thickness,dz1);vertex(cx1,top1+thickness,cz1);vertex(ax,top0+thickness,az);
  shade(.77f);vertex(ax,top0,az);vertex(ax,top0+thickness,az);vertex(cx1,top1+thickness,cz1);vertex(cx1,top1,cz1);
  shade(.91f);vertex(dx1,top1,dz1);vertex(dx1,top1+thickness,dz1);vertex(bx,top0+thickness,bz);vertex(bx,top0,bz);
  shade(.72f);vertex(bx,top0,bz);vertex(bx,top0+thickness,bz);vertex(ax,top0+thickness,az);vertex(ax,top0,az);
  shade(.82f);vertex(cx1,top1,cz1);vertex(cx1,top1+thickness,cz1);vertex(dx1,top1+thickness,dz1);vertex(dx1,top1,dz1);
  glColor3f(stoneR,stoneG,stoneB);
 };
 // v2.203: secondary diagonal lierne ribs connect the four inner bays.
 // Each is sampled against the SAME curved vault field as the main ribs;
 // these are short overhead decorative members, not full-span beams.
 // Avoid the lantern footprint at the center and terminate at existing
 // lattice intersections. A subdued shade keeps the primary ribs legible.
 for(int sx=-1;sx<=1;sx+=2)for(int sz=-1;sz<=1;sz+=2){
  constexpr int kLierneSegments=18;
  for(int segment=0;segment<kLierneSegments;++segment){
   const double t0=double(segment)/kLierneSegments;
   const double t1=double(segment+1)/kLierneSegments;
   // The inner end starts beyond the lantern ring, avoiding an
   // overlapping diagonal cross over the suspended centerpiece.
   const double u0=.39+.61*t0,u1=.39+.61*t1;
   const double ax=sx*2.40*u0,az=sz*2.40*u0;
   const double bx=sx*2.40*u1,bz=sz*2.40*u1;
   // Subdivide the stone along its length so its crown follows the
   // curved soffit. The former single flat top could cut through it.
   constexpr int kSubsteps=6; // v2.213: finer curved stone fitting at bay transitions
   const double half=.025; // v2.213: narrower secondary ribs preserve primary vault hierarchy
   // v2.214: use one conservative lift for the entire dressed stone course.
   // Independent per-substep lifts introduced vertical cracks at shared joins.
   // The vault field is quadratic, so sample each substep at five points
   // and choose a single lift for all six pieces of the course.
   const double courseUx=(bx-ax)/std::hypot(bx-ax,bz-az);
   const double courseUz=(bz-az)/std::hypot(bx-ax,bz-az);
   const double courseNormalX=-courseUz*half,courseNormalZ=courseUx*half;
   const auto courseSoffit=[&](double x,double z){
    return std::max(cathedralRoofMeshHeight((x+courseNormalX)/vaultHalf,(z+courseNormalZ)/vaultHalf),
                    cathedralRoofMeshHeight((x-courseNormalX)/vaultHalf,(z-courseNormalZ)/vaultHalf));
   };
   // v2.217: a course-wide lift must include the complete swept shoulder
   // envelope. Sample both shoulders at all substep endpoints and quarters,
   // so adjacent substeps cannot acquire incompatible roof intersections.
   double courseLift=0.;
   for(int fit=0;fit<kSubsteps;++fit){
    const double f0=double(fit)/kSubsteps,f1=double(fit+1)/kSubsteps;
    const double x0=ax+(bx-ax)*f0,z0=az+(bz-az)*f0;
    const double x1=ax+(bx-ax)*f1,z1=az+(bz-az)*f1;
    const double length=std::hypot(x1-x0,z1-z0);
    const double extension=std::min(.003,length*.05);
    const double e0=fit==0?0.:extension,e1=fit==kSubsteps-1?0.:extension;
    const double sx0=x0-courseUx*e0,sz0=z0-courseUz*e0;
    const double sx1=x1+courseUx*e1,sz1=z1+courseUz*e1;
    const double h0=courseSoffit(sx0,sz0),h1=courseSoffit(sx1,sz1);
    for(int sample=1;sample<4;++sample){
     const double t=double(sample)/4.;
     const double surface=courseSoffit(sx0+(sx1-sx0)*t,sz0+(sz1-sz0)*t);
     courseLift=std::max(courseLift,h0*(1.-t)+h1*t-surface);
    }
   }
   for(int sub=0;sub<kSubsteps;++sub){
    const double f0=double(sub)/kSubsteps,f1=double(sub+1)/kSubsteps;
    const double q0x=ax+(bx-ax)*f0,q0z=az+(bz-az)*f0;
    const double q1x=ax+(bx-ax)*f1,q1z=az+(bz-az)*f1;
    const double midf=(f0+f1)*.5;
    const double qmx=ax+(bx-ax)*midf,qmz=az+(bz-az)*midf;
    // v2.209: keep a shared height field at every segment boundary.
    // Per-substep minimum-height corrections caused adjacent stones to
    // acquire different end heights and visibly separate on curved vaults.
    // The rib TOP follows the vault soffit, while its thickness projects
    // DOWNWARD, rather than intruding into the roof surface.
    const double clearance=.006; // v2.213: modest extra roof separation
    // Small longitudinal overlap prevents cracks between neighboring
    // pitched masonry segments under floating-point rasterization.
    // The shared endpoint heights remain unchanged for continuity.
    const double vx=q1x-q0x,vz=q1z-q0z;
    const double segmentLength=std::hypot(vx,vz);
    // Never normalize a degenerate segment (including procedural edge cases).
    if(segmentLength<1e-7)continue;
    const double overlap=std::min(.003,segmentLength*.05); // v2.213: limit stacked coplanar joint overdraw
    const double ux=vx/segmentLength,uz=vz/segmentLength;
    const double end0=(sub==0)?0.:overlap;
    const double end1=(sub==kSubsteps-1)?0.:overlap;
    const double crown=std::clamp(1.-std::hypot(qmx,qmz)/3.4,0.,1.);
    const double ribDepth=.025+.009*crown; // v2.213: reduce junction crowding
    // A finite-width diagonal rib must fit the soffit at BOTH outer
    // shoulders, not only at its centerline. Otherwise the upper corners
    // pierce the curved ceiling near the diagonal bay edges.
    const double normalX=-uz*half,normalZ=ux*half;
    const auto safeSoffit=[&](double x,double z){
     return std::max(cathedralRoofMeshHeight((x+normalX)/vaultHalf,(z+normalZ)/vaultHalf),
                     cathedralRoofMeshHeight((x-normalX)/vaultHalf,(z-normalZ)/vaultHalf));
    };
    // v2.211: the sloped stone top must be safe at the actual extended
    // endpoints AND at its midpoint. Sampling only the unextended ends
    // could pierce the vault where the roof curvature changes fastest.
    const double startX=q0x-ux*end0,startZ=q0z-uz*end0;
    const double finishX=q1x+ux*end1,finishZ=q1z+uz*end1;
    const double startSoffit=safeSoffit(startX,startZ);
    const double finishSoffit=safeSoffit(finishX,finishZ);
    // All quarter/midpoint curvature checks are evaluated once for the
    // complete stone course above, not independently for each substep.
    const double top0=startSoffit-clearance-ribDepth;
    const double top1=finishSoffit-clearance-ribDepth;
    stoneColor(brightness*(.48f+.025f*(segment%3)));
    // v2.218: courseLift already bounds the curvature error of EVERY
    // substep (including the swept shoulders). Applying the same error a
    // second time per substep produced mismatched heights at shared joints.
    // Keep a single finite course-wide adjustment for all six pieces.
    const double safeCourseLift=std::isfinite(courseLift)?std::max(0.,courseLift):0.;
    const double adjustedTop0=top0-safeCourseLift;
    const double adjustedTop1=top1-safeCourseLift;
    if(!std::isfinite(adjustedTop0)||!std::isfinite(adjustedTop1))continue;
    // The curvature fit moves the top into the roof. Extend the underside
    // by that same amount so both endpoints still overlap the owning soffit
    // and project into the room (positive Y is down).
    stoneDiagonalRib(cx+startX,cy+startZ,cx+finishX,cy+finishZ,
                     adjustedTop0,adjustedTop1,
                     cathedral::attachedRibDepth(ribDepth,clearance,safeCourseLift,kRibInset),half);
   }
  }
 }
 // v2.219: anchor each springer to the actual beginning of its diagonal
 // rib, instead of placing three horizontal blocks entirely BELOW the
 // soffit.  The earlier collars began at soffit+.004 while the ribs ended
 // at soffit-.006 (downward-positive Y), leaving a visible floating gap.
 // Sample both shoulders and the entire collar footprint conservatively;
 // overlap the rib by a small amount so it reads as a load-bearing joint.
 for(int sx=-1;sx<=1;sx+=2)for(int sz=-1;sz<=1;sz+=2){
  const double px=sx*2.40*.39,pz=sz*2.40*.39;
  constexpr double kCollarHalf=.073;
  constexpr double kCollarDepth=.055;
  double collarSoffit=-std::numeric_limits<double>::infinity();
  for(int ix=-1;ix<=1;++ix)for(int iz=-1;iz<=1;++iz){
   collarSoffit=std::max(collarSoffit,
     cathedralRoofMeshHeight((px+ix*kCollarHalf)/vaultHalf,(pz+iz*kCollarHalf)/vaultHalf));
  }
  if(!std::isfinite(collarSoffit))continue;
  // In this renderer increasing Y is downward. Begin slightly above the
  // visible soffit to interlock with the rib, and project below it.
  // v2.220: derive the collar's lower attachment from the SAME first
  // lierne course as the rib. The previous fixed -.020 offset could leave
  // a seam after the course-wide curvature lift moved the rib downward.
  const double innerU=.39;
  const double nextU=.39+.61/18.;
  const double ribX0=sx*2.40*innerU,ribZ0=sz*2.40*innerU;
  const double ribX1=sx*2.40*nextU,ribZ1=sz*2.40*nextU;
  const double ribLen=std::hypot(ribX1-ribX0,ribZ1-ribZ0);
  if(ribLen<1e-7)continue;
  const double ribNx=-(ribZ1-ribZ0)/ribLen*.025;
  const double ribNz=(ribX1-ribX0)/ribLen*.025;
  const auto ribSoffit=[&](double t){
   const double x=ribX0+(ribX1-ribX0)*t;
   const double z=ribZ0+(ribZ1-ribZ0)*t;
   return std::max(cathedralRoofMeshHeight((x+ribNx)/vaultHalf,(z+ribNz)/vaultHalf),
                   cathedralRoofMeshHeight((x-ribNx)/vaultHalf,(z-ribNz)/vaultHalf));
  };
  // The concavity correction is evaluated over the whole first course,
  // mirroring the rib clearance envelope rather than assuming a flat roof.
  double attachmentLift=0.;
  for(int sub=0;sub<6;++sub){
   const double a=double(sub)/6.,b=double(sub+1)/6.;
   const double ha=ribSoffit(a),hb=ribSoffit(b);
   for(int quarter=1;quarter<4;++quarter){
    const double t=double(quarter)/4.;
    attachmentLift=std::max(attachmentLift,ha*(1.-t)+hb*t-ribSoffit(a+(b-a)*t));
   }
  }
  if(!std::isfinite(attachmentLift))continue;
  const double attachmentTop=ribSoffit(0.)-.006-(.025+.009*std::clamp(1.-std::hypot(ribX0,ribZ0)/3.4,0.,1.))-attachmentLift;
  // Begin within the vault and extend below the rib's exposed top.
  const double collarTop=std::min(collarSoffit-.020,attachmentTop-.012);
  for(int layer=0;layer<3;++layer){
   const double width=kCollarHalf*(1.-.14*layer);
   const double y0=collarTop+layer*.019;
   const double y1=std::min(std::max(collarSoffit+kCollarDepth,attachmentTop+.018),y0+.025);
   if(y1<=y0)continue;
   stoneColor(brightness*(.57f+.09f*(layer%2)));
   stoneBox(cx+px-width,y0,cy+pz-width,
            cx+px+width,y1,cy+pz+width);
  }
 }
 // v2.201: crossing bosses remain at the eight outer intersections. The
 // central crossing belongs to the existing suspended lantern, which has
 // its own crown boss; drawing both created overlapping coplanar masonry.
 // v2.200: six-sided-looking stepped crossing bosses at the nine rib
 // intersections. The boss anchors to the shared curved soffit rather than
 // a constant-height plane; its lower face is visible from the nave floor.
 for(int ix=-1;ix<=1;++ix)for(int iz=-1;iz<=1;++iz){
  if(ix==0 && iz==0)continue; // lantern owns center crossing
  const double bx=ix*2.40,bz=iz*2.40;
  const double y=cathedralRoofMeshHeight(bx/vaultHalf,bz/vaultHalf);
  const double bossWidth=.105;
  const double bossProjection=kRibProjection+kRibCrownRelief*std::max(0.,1.-std::abs(bx)/4.42);
  stoneColor(brightness*(.58f+.04f*((ix+iz+6)%2)));
  stoneBox(cx+bx-bossWidth,y-.008,cy+bz-bossWidth,
           cx+bx+bossWidth,y+bossProjection+.022,cy+bz+bossWidth);
  stoneColor(brightness*.80f);
  stoneBox(cx+bx-bossWidth*.72,y+bossProjection+.019,cy+bz-bossWidth*.72,
           cx+bx+bossWidth*.72,y+bossProjection+.035,cy+bz+bossWidth*.72);
 }
 // v1.53: chamber-scale suspended crossing lantern, visible from BELOW.
 // Corner pinnacles are above the roof and are not the nave's interior focal
 // point. This lantern is tied to the center rib crossing and projects below
 // the continuous vault. All components stay in the decorative overhead zone
 // (lowest y=.645); there are no collision, AI, or sector-light changes.
 const int lanternStyle=int((seed>>23)&3u);
 const double ringHalf=.80+.12*lanternStyle;
 // v1.72: the lantern's old hangers stopped at Y=.772, leaving an
 // air gap below the actual soffit (Y about .807 at these locations).
 // Connect the hangers directly to the shared vault height field. A
 // slight overlap at the soffit hides the joint without z-fighting.
 // These decorative rods stay overhead and never affect collision.
 for(int axis=0;axis<2;++axis)for(int sign=-1;sign<=1;sign+=2){
  const double u=axis==0?sign*ringHalf/vaultHalf:0.;
  const double v=axis==1?sign*ringHalf/vaultHalf:0.;
  const double hangerEnd=vaultHeight(u,v)+.006;
  setBoxTint(.29f*brightness,.23f*brightness,.16f*brightness);
  if(axis==0)stoneBox(cx+sign*ringHalf-.045,.697,cy-.050,
                              cx+sign*ringHalf+.045,hangerEnd,cy+.050);
  else stoneBox(cx-.050,.697,cy+sign*ringHalf-.045,
                        cx+.050,hangerEnd,cy+sign*ringHalf+.045);
 }
 // A centered crown boss makes the suspended assembly read as a single
 // roof-mounted fixture, not four unrelated rods around an open square.
 stoneColor(.72f*brightness,.014f);
 stoneBox(cx-.105,.707,cy-.105,cx+.105,vaultHeight(0.,0.)+.008,cy+.105);
 // Open square lantern crown: four separate rails, never a ceiling-filling slab.
 setBoxTint(.48f*brightness,.35f*brightness,.19f*brightness);
 for(int side=0;side<4;++side){
  const double edge=(side%2==0?-ringHalf:ringHalf);
  if(side<2)stoneBox(cx-ringHalf,.685,cy+edge-.060,
                            cx+ringHalf,.711,cy+edge+.060);
  else stoneBox(cx+edge-.060,.685,cy-ringHalf,
                        cx+edge+.060,.711,cy+ringHalf);
 }
 // Four luminous-looking inset lanterns: emissive-colored geometry only;
 // their colors do not pretend to be a new dynamic lighting system.
 for(int sx=-1;sx<=1;sx+=2)for(int sy=-1;sy<=1;sy+=2){
  const double lx=cx+sx*ringHalf,lz=cy+sy*ringHalf;
  setBoxTint(.25f*brightness,.20f*brightness,.14f*brightness);
  stoneBox(lx-.105,.655,lz-.105,lx+.105,.694,lz+.105);
  const float source=.65f+.35f*brightness;
  if(((int(sx>0)+int(sy>0)+design)&1)==0)setBoxTint(.95f*source,.62f*source,.26f*source,true);
  else setBoxTint(.32f*source,.68f*source,.90f*source,true);
  stoneBox(lx-.070,.645,lz-.070,lx+.070,.671,lz+.070);
 }
 // Heavy central pendant masks the structural intersection and creates a
 // distinctive silhouette from the player's low-angle viewpoint.
 stoneColor(.73f*brightness);
 stoneBox(cx-.23,.670,cy-.23,cx+.23,.745,cy+.23);
 stoneColor(.43f*brightness);
 stoneBox(cx-.125,.645,cy-.125,cx+.125,.676,cy+.125);
 // v1.21: four paired Gothic arcade crowns along the nave perimeter.
 // Decorative overhead geometry only: no new collision or door occlusion.
 // A pointed two-sided profile avoids the former flat lintel silhouette.
 for(int side=0;side<4;++side){
  const bool alongX=side<2;
  // Engage the same wall plane as the perimeter bearing courses.
  const double fixed=(side%2==0?-1.:1.)*(kBearingWall-cathedral::bearingInset);
  for(int bay=-1;bay<=1;++bay){
   const double center=bay*2.35;
   // v2.419: replace axis-aligned stepped arcade crowns with continuous
   // directional masonry. Both orders use the same Gothic arch curve.
   // v2.420: corrected inverted arch elevation: crowns rise above springers.
   // Keeping the center and springline endpoints shared prevents seams.
   for(int order=0;order<2;++order){
    const auto arch=cathedral::arcadeOrder(order);
    const double span=arch.span;
    const double rise=arch.rise;
    const double spring=arch.spring;
    const double inset=(fixed<0?1.:-1.)*arch.inset;
    const double depth=fixed+inset;
    const double width=order==0?.024:.016;
    for(int half=-1;half<=1;half+=2){
     constexpr int kSegments=24;
     for(int segment=0;segment<kSegments;++segment){
      const double u0=double(segment)/kSegments;
      const double u1=double(segment+1)/kSegments;
      const double a=center+half*span*(1.0-u0);
      const double b=center+half*span*(1.0-u1);
      // v2.421: a true pointed Gothic crown uses two straight rising
      // flanks, meeting at a cusp. The former quadratic had a rounded top.
      // vertex() uses upward-positive height: feet stay at the
      // capital elevation and both halves rise to their common crown.
      const double y0=cathedral::arcadeHeight(spring,rise,u0);
      const double y1=cathedral::arcadeHeight(spring,rise,u1);
      const float tint=brightness*float((order==0?.73:.63)+.025*(segment%3));
      setBoxTint(.55f*tint,.56f*tint,.61f*tint);
      if(alongX)stoneBeam(cx+a,y0,cy+depth,cx+b,y1,cy+depth,width,.024);
      else stoneBeam(cx+depth,y0,cy+a,cx+depth,y1,cy+b,width,.024);
     }
    }
   }
   // v1.22: layered springer capitals visually join each arcade crown
   // to the perimeter masonry. These remain roof-only decoration and
   // deliberately never extend into player-height collision space.
   for(int endpoint=-1;endpoint<=1;endpoint+=2){
    const double pos=center+endpoint*cathedral::arcadeOrder(0).span;
    const float shade=brightness*float(.82+.04*((bay+2)%3));
    setBoxTint(.35f*shade,.39f*shade,.47f*shade);
    if(alongX){
     stoneBox(cx+pos-.16,.765,cy+fixed-.14,cx+pos+.16,.81,cy+fixed+.14);
     stoneBox(cx+pos-.12,.70,cy+fixed-.105,cx+pos+.12,.765,cy+fixed+.105);
    }else{
     stoneBox(cx+fixed-.14,.765,cy+pos-.16,cx+fixed+.14,.81,cy+pos+.16);
     stoneBox(cx+fixed-.105,.70,cy+pos-.12,cx+fixed+.105,.765,cy+pos+.12);
    }
   }
   // v1.23: paired hanging clustered pilasters bridge the arcade springer
   // capitals and the high roof beams. All geometry remains overhead-only.
   // The tapered shaft and three bands establish a readable load path.
   for(int endpoint=-1;endpoint<=1;endpoint+=2){
    const double pos=center+endpoint*cathedral::arcadeOrder(0).span;
    const float shade=brightness*float(.79+.035*((bay+2)%3));
    // Fit the column head to its owning roof, including the full shaft
    // footprint. A fixed head height can stop short on a rising facet.
    double shaftTop=.81;
    for(int tangent=-1;tangent<=1;++tangent)for(int normal=-1;normal<=1;++normal){
     const double a=pos+tangent*.085;
     const double d=fixed+normal*cathedral::pierHalfDepth;
     const double roof=cathedralRoofMeshHeight((alongX?a:d)/vaultHalf,
                                              (alongX?d:a)/vaultHalf);
     shaftTop=std::max(shaftTop,roof+cathedral::supportOverlap);
    }
    setBoxTint(.33f*shade,.37f*shade,.44f*shade);
    if(alongX){
     stoneBox(cx+pos-.085,.805,cy+fixed-cathedral::pierHalfDepth,cx+pos+.085,shaftTop,cy+fixed+cathedral::pierHalfDepth);
     stoneBox(cx+pos-.13,shaftTop-.029,cy+fixed-.12,cx+pos+.13,shaftTop+.014,cy+fixed+.12);
    }else{
     stoneBox(cx+fixed-cathedral::pierHalfDepth,.805,cy+pos-.085,cx+fixed+cathedral::pierHalfDepth,shaftTop,cy+pos+.085);
     stoneBox(cx+fixed-.12,shaftTop-.029,cy+pos-.13,cx+fixed+.12,shaftTop+.014,cy+pos+.13);
    }
    // Flanking thin shafts make the pilaster read as clustered Gothic masonry.
    glColor3f(.45f*shade,.48f*shade,.54f*shade);
    for(int flank=-1;flank<=1;flank+=2){
     const double offset=flank*.105;
     if(alongX)stoneBox(cx+pos+offset-.026,.808,cy+fixed-.047,cx+pos+offset+.026,shaftTop,cy+fixed+.047);
     else stoneBox(cx+fixed-.047,.808,cy+pos+offset-.026,cx+fixed+.047,shaftTop,cy+pos+offset+.026);
    }
   }
   // v1.25: articulated impost transition linking the inner arch order
   // to its paired springer capitals. All segments remain roof decoration.
   for(int endpoint=-1;endpoint<=1;endpoint+=2){
    // v2.421: align the inner impost with its .82-span springline.
    // The old .87 placement left a visible gap at each arch foot.
    const auto arch=cathedral::arcadeOrder(1);
    const double pos=center+endpoint*arch.span;
    const double inset=(fixed<0?1.:-1.)*arch.inset;
    const float transitionShade=brightness*float(.74+.035*((bay+3)%3));
    glColor3f(.49f*transitionShade,.51f*transitionShade,.56f*transitionShade);
    // A slender keystone seat physically bridges the impost and spring.
    setBoxTint(.52f*transitionShade,.55f*transitionShade,.61f*transitionShade);
    if(alongX)stoneBox(cx+pos-.052,.768,cy+fixed+inset-.038,
                       cx+pos+.052,.804,cy+fixed+inset+.038);
    else stoneBox(cx+fixed+inset-.038,.768,cy+pos-.052,
                  cx+fixed+inset+.038,.804,cy+pos+.052);
    if(alongX){
     stoneBox(cx+pos-.115,.694,cy+fixed+inset-.06,
                      cx+pos+.115,.741,cy+fixed+inset+.06);
     stoneBox(cx+pos-.14,.741,cy+std::min(fixed-.11,fixed+inset-.07),
                      cx+pos+.14,.774,cy+std::max(fixed+.11,fixed+inset+.07));
    }else{
     stoneBox(cx+fixed+inset-.06,.694,cy+pos-.115,
                      cx+fixed+inset+.06,.741,cy+pos+.115);
     stoneBox(cx+std::min(fixed-.11,fixed+inset-.07),.741,cy+pos-.14,
                      cx+std::max(fixed+.11,fixed+inset+.07),.774,cy+pos+.14);
    }
   }
   // v2.419: the two directional arch orders meet at their actual
   // centerline. No disconnected rectangular boss is placed below them.
  }
 }
 // Recessed lantern coffers: restrained emissive-looking geometry, no claim
 // of dynamic light propagation or shadow casting.
 const float r=(design&1)?.82f:.28f,g=(design&1)?.48f:.72f,b=(design&1)?.24f:1.f;
 for(int ix=-1;ix<=1;++ix)for(int iy=-1;iy<=1;++iy){
  const double px=cx+ix*2.35,py=cy+iy*2.35;
  setBoxTint(.26f*brightness,.22f*brightness,.16f*brightness);
  stoneBox(px-.38,.845,py-.38,px+.38,.92,py+.38);
  const float source=.65f+.35f*brightness;
  setBoxTint(r*source,g*source,b*source,true);
  stoneBox(px-.23,.83,py-.23,px+.23,.847,py+.23);
 }
 flushStoneBatch();
}
// v0.37: suspended architectural galleries and crossing bridge. These are
// VISUAL overhead meshes, not collision-enabled or player-accessible floors.
// Only draw in nine-by-nine open roofed rooms; never obstruct the ground path.
void drawSuspendedGallery(const World& w,int x,int y,int palette,float light){
 // Galleries and cathedral roofs cannot occupy the same 9x9 volume.
 if(dominantRoofFootprint(w,x,y)!=0)return;
 if(x<4||y<4||x+4>=w.width()||y+4>=w.height())return;
 if(x%9!=4||y%9!=4)return;
 for(int dy=-4;dy<=4;++dy)for(int dx=-4;dx<=4;++dx){
  int tx=x+dx,ty=y+dy;
  if(w.solid(tx,ty)||outdoor(w,tx,ty)||w.rows[ty][tx]!='.')return;
 }
 const unsigned seed=fixtureHash(x/9,y/9,palette);
 if((seed&3u)==0u)return; // not every chamber has a suspended gallery
 const float l=std::clamp(light,.24f,1.1f);
 const double h=.57; // suspended below roof, above ground clearance
 glDisable(GL_TEXTURE_2D);
 glBegin(GL_QUADS); // v2.457: batch all unchanged untextured cuboids
 glColor3f(.35f*l,.42f*l,.49f*l);
 // Four elevated perimeter platforms and transverse skybridge.
 emitArchitecturalBox(x-3.4,h,y-3.4,x+4.4,h+.055,y-2.75);
 emitArchitecturalBox(x-3.4,h,y+3.75,x+4.4,h+.055,y+4.4);
 emitArchitecturalBox(x-3.4,h,y-2.75,x-2.75,h+.055,y+3.75);
 emitArchitecturalBox(x+3.75,h,y-2.75,x+4.4,h+.055,y+3.75);
 emitArchitecturalBox(x-2.75,h,y+.30,x+3.75,h+.065,y+.70);
 // Guard rails are clearly separated from the deck surface.
 glColor3f(.56f*l,.59f*l,.65f*l);
 for(int i=-3;i<=4;++i){
  const double px=x+.5+i;
  emitArchitecturalBox(px-.035,h+.06,y-3.38,px+.035,h+.24,y-3.33);
  emitArchitecturalBox(px-.035,h+.06,y+4.33,px+.035,h+.24,y+4.38);
 }
 emitArchitecturalBox(x-3.35,h+.22,y-3.39,x+4.35,h+.25,y-3.32);
 emitArchitecturalBox(x-3.35,h+.22,y+4.32,x+4.35,h+.25,y+4.39);
 // Under-deck support struts and luminous bridge spine.
 glColor3f(.22f*l,.29f*l,.38f*l);
 for(int i=-2;i<=2;i+=2)
  emitArchitecturalBox(x+.5+i-.09,h-.19,y+.31,x+.5+i+.09,h,y+.69);
 const bool warm=(seed&4u)!=0u;
 glColor3f((warm?.94f:.25f)*l,(warm?.55f:.75f)*l,(warm?.24f:.98f)*l);
 emitArchitecturalBox(x-2.55,h+.066,y+.46,x+3.55,h+.077,y+.54);
 glEnd();
}
void drawComposedCeiling(const World& w,int x,int y,int palette,float light){
 if(outdoor(w,x,y) || spatialZone(w,x,y)!=1)return;
 if(w.rows[y][x]!='.')return;
 for(int oy=-1;oy<=1;++oy)for(int ox=-1;ox<=1;++ox)
  if(w.solid(x+ox,y+oy)||outdoor(w,x+ox,y+oy))return;
 const int purpose=roomPurpose(w,x,y,palette);
 glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,architecturalTextures[2]);
 const float c=std::clamp(light,.25f,1.1f);
 if(geometryProbeMode()==2){glDisable(GL_TEXTURE_2D);glColor3f(1.f,0.f,0.f);}
 else glColor3f(.34f*c,.39f*c,.44f*c);
 architecturalTexturedBox(x+.07,.945,y+.07,x+.93,.97,y+.13);
 architecturalTexturedBox(x+.07,.945,y+.87,x+.93,.97,y+.93);
 architecturalTexturedBox(x+.07,.945,y+.13,x+.13,.97,y+.87);
 architecturalTexturedBox(x+.87,.945,y+.13,x+.93,.97,y+.87);
 if(purpose==3||purpose==5){
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[1]);
  glColor3f(.57f*c,.67f*c,.73f*c);
  architecturalTexturedBox(x+.37,.956,y+.37,x+.63,.965,y+.63);
 }
 glDisable(GL_TEXTURE_2D);
}
void wall(double x1,double y1,double x2,double y2){
 vertex(x1,0,y1);vertex(x2,0,y2);vertex(x2,1,y2);vertex(x1,1,y1);
}
// Procedural GPU material textures: generated once per game palette and reused each frame.
GLuint materialTextures[9]={0};
GLuint architecturalTextures[3]={0};
int materialPalette=-1;
void prepareMaterials(int palette){
 if(materialPalette==palette && materialTextures[0])return;
 if(materialTextures[0])glDeleteTextures(9,materialTextures);
 if(architecturalTextures[0]){glDeleteTextures(3,architecturalTextures);architecturalTextures[0]=architecturalTextures[1]=architecturalTextures[2]=0;}
 glGenTextures(9,materialTextures);
 const unsigned char bases[6][3]={{116,122,135},{112,85,92},{65,140,123},{147,122,81},{85,109,155},{128,93,132}};
 for(int t=0;t<9;++t){
  unsigned char pixels[64*64*3];
  for(int y=0;y<64;++y)for(int x=0;x<64;++x){
   const int noise=((x*37+y*71+x*y*3+palette*41)%39)-19;
   const bool seam=t%3==0&&(y%16<2 || (x+((y/16)%2)*8)%32<2);
   const bool grid=t%3!=0&&(x%16==0||y%16==0);
   const float factor=t%3==0?1.f:t%3==1?.67f:.50f;
   for(int c=0;c<3;++c)pixels[(y*64+x)*3+c]=static_cast<unsigned char>(std::clamp(int(bases[palette%6][c]*factor)+noise-(seam?35:grid?15:0),0,255));
  }
  glBindTexture(GL_TEXTURE_2D,materialTextures[t]);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,64,64,0,GL_RGB,GL_UNSIGNED_BYTE,pixels);
 }
 // Separate reusable architectural materials: brushed metal, a detailed
 // control display, and reinforced structural plating. Deterministic pixels.
 if(!architecturalTextures[0])glGenTextures(3,architecturalTextures);
 for(int t=0;t<3;++t){
  unsigned char px[64*64*3];
  for(int y=0;y<64;++y)for(int x=0;x<64;++x){
   const int n=((x*23+y*41+x*y*3+palette*7)%21)-10;
   const bool border=(x<5||y<5||x>=59||y>=59);
   const bool bolt=((x==9||x==54)&&(y==9||y==54));
   const bool rib=(x%16<2 || y%16<2);
   const bool screen=t==1 && x>10&&x<53&&y>10&&y<45;
   const bool trace=screen && (y%7==0 && x<18+(y*13)%31);
   int r=t==0?55:t==1?32:105,g=t==0?68:t==1?70:103,b=t==0?76:t==1?83:91;
   if(t==1 && screen){r=trace?45:8;g=trace?218:63;b=trace?170:76;}
   if(t==1 && y>=49 && y<=54 && x>=12 && x<=51 && x%9<6){r=176;g=135;b=47;}
   if(t==2 && rib){r=43;g=47;b=53;}
   if(border){r/=2;g/=2;b/=2;}
   if(bolt){r=190;g=192;b=175;}
   const int i=(y*64+x)*3;
   px[i]=static_cast<unsigned char>(std::clamp(r+n,0,255));
   px[i+1]=static_cast<unsigned char>(std::clamp(g+n,0,255));
   px[i+2]=static_cast<unsigned char>(std::clamp(b+n,0,255));
  }
  glBindTexture(GL_TEXTURE_2D,architecturalTextures[t]);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,64,64,0,GL_RGB,GL_UNSIGNED_BYTE,px);
 }
 materialPalette=palette;
}
// Prefer the artwork generated for this particular game; retain procedural fallback.
// v0.45: Visible ceiling fixtures share the exact 7x7 light-source lattice
// used by ProceduralLighting::sample. Never put fixtures inside solid tiles.
void drawProceduralLuminaire(const World& w,int x,int y,unsigned palette){
 if(w.solid(x,y)||outdoor(w,x,y))return;
 if(x%7!=3||y%7!=3)return;
 const unsigned h=ProceduralLighting::hash(x/7,y/7,palette);
 const double cx=x+.5,cz=y+.5;
 const double roof=.945;
 const float color[4][3]={{1.f,.62f,.30f},{.35f,.70f,1.f},{.40f,1.f,.70f},{.94f,.45f,1.f}};
 const float* c=color[h%4u];
 glDisable(GL_TEXTURE_2D);
 glBegin(GL_QUADS); // v2.457: batch all unchanged untextured cuboids
 // Recessed socket, mounting bolts and hanging luminous diffuser.
 glColor3f(.13f,.16f,.21f);
 emitArchitecturalBox(cx-.34,roof-.045,cz-.34,cx+.34,roof+.018,cz+.34);
 glColor3f(.36f,.40f,.46f);
 emitArchitecturalBox(cx-.26,roof-.085,cz-.26,cx+.26,roof-.038,cz+.26);
 glColor3f(c[0]*.90f,c[1]*.90f,c[2]*.90f);
 emitArchitecturalBox(cx-.20,roof-.12,cz-.20,cx+.20,roof-.085,cz+.20);
 glColor3f(c[0]*.30f,c[1]*.30f,c[2]*.30f);
 for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2)
  emitArchitecturalBox(cx+i*.265-.026,roof-.11,cz+j*.265-.026,cx+i*.265+.026,roof-.045,cz+j*.265+.026);
 glEnd();
}
void loadGeneratedMaterials(){
 static bool attempted=false;
 if(attempted)return;
 attempted=true;
 const char* names[3]={"wall.bmp","floor.bmp","ceiling.bmp"};
 for(int i=0;i<9;++i){
  const int variant=i/3, kind=i%3;
  const std::string filename=std::string(names[kind]).substr(0,std::string(names[kind]).size()-4)+(variant?"_"+std::to_string(variant):"")+".bmp";
  const auto file=(std::filesystem::path("assets/generated")/filename).string();
  SDL_Surface* bmp=nullptr;
  const char* basePath=SDL_GetBasePath();
  if(basePath){
   const auto absolute=(std::filesystem::path(basePath)/"assets/generated"/filename).string();
   bmp=SDL_LoadBMP(absolute.c_str());
  }
  if(!bmp)bmp=SDL_LoadBMP(file.c_str());
  if(!bmp){std::fprintf(stderr,"RFF: material missing: %s (%s)\n",filename.c_str(),SDL_GetError());continue;}
  SDL_Surface* rgba=SDL_ConvertSurface(bmp,SDL_PIXELFORMAT_RGBA32);
  SDL_DestroySurface(bmp);
  if(!rgba)continue;
  if(!materialTextures[i])glGenTextures(1,&materialTextures[i]);
  glBindTexture(GL_TEXTURE_2D,materialTextures[i]);
  glPixelStorei(GL_UNPACK_ALIGNMENT,1);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,rgba->w,rgba->h,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba->pixels);
  SDL_DestroySurface(rgba);
  std::fprintf(stdout,"RFF: loaded generated material: %s\n",filename.c_str());
 }
}
GLuint spriteTextures[2]={0,0};
bool spritesAttempted=false;
void loadSpriteSheets(const std::string& directory){
 if(spritesAttempted)return;
 spritesAttempted=true;
 for(int i=0;i<2;++i){
  auto file=(std::filesystem::path(directory)/(i==0?"enemy_sheet.bmp":"weapon_sheet.bmp")).string();
  SDL_Surface* surface=nullptr;
  bool generatedFallback=false;
  const char* executableDir=SDL_GetBasePath();
  if(executableDir){
   auto absolute=(std::filesystem::path(executableDir)/"assets/generated"/(i==0?"enemy_sheet.bmp":"weapon_sheet.bmp")).string();
   surface=SDL_LoadBMP(absolute.c_str());
  }
  if(!surface)surface=SDL_LoadBMP(file.c_str());
  // Windows launches may have a different working directory. Resolve assets
  // relative to the actual executable before falling back to a color quad.
  if(!surface){
   const char* base=SDL_GetBasePath();
   if(base){
    file=(std::filesystem::path(base)/"assets/generated"/(i==0?"enemy_sheet.bmp":"weapon_sheet.bmp")).string();
    surface=SDL_LoadBMP(file.c_str());
   }
  }
  if(!surface){
   std::fprintf(stderr,"RFF: sprite BMP load failed: %s; SDL: %s\n",file.c_str(),SDL_GetError());
   // Never render a solid-color enemy billboard if generated assets are absent.
   // Make a four-pose transparent silhouette sheet directly in memory.
   SDL_Log("RFF: sprite asset unavailable: %s; using procedural silhouette",file.c_str());
   if(i==0){
    generatedFallback=true;
    const int fw=32, h=48;
    SDL_Surface* fallback=SDL_CreateSurface(fw*4,h,SDL_PIXELFORMAT_RGBA32);
    if(fallback){
     SDL_FillSurfaceRect(fallback,nullptr,SDL_MapRGBA(SDL_GetPixelFormatDetails(fallback->format),nullptr,8,10,16,255));
     auto* data=static_cast<Uint8*>(fallback->pixels);
     for(int pose=0;pose<4;++pose)for(int y=0;y<h;++y)for(int x=0;x<fw;++x){
      double cx=x-15.5, yy=y;
      bool head=(cx*cx/48.0+(yy-11)*(yy-11)/55.0<1.0);
      bool torso=(yy>=18&&yy<34&&std::abs(cx)<(10-(yy-18)*.12));
      bool legs=(yy>=34&&yy<46&&((x>=7&&x<=13)||(x>=18&&x<=24)));
      bool arms=(yy>=21&&yy<34&&(x>=3&&x<=7||x>=24&&x<=28));
      if(pose==2&&yy>=12&&yy<24&&x>=24&&x<=30)arms=true;
      if(pose==3&&yy>=34&&yy<46)legs=(x>=5&&x<=12||x>=20&&x<=27);
      if(!(head||torso||legs||arms))continue;
      Uint8* pixel=data+y*fallback->pitch+(pose*fw+x)*4;
      pixel[0]=head?185:torso?110:72;pixel[1]=head?196:torso?145:105;pixel[2]=head?135:torso?82:62;pixel[3]=255;
     }
     surface=fallback;
    }
   }
   if(!surface)continue;
  }
  SDL_Surface* rgb=SDL_ConvertSurface(surface,SDL_PIXELFORMAT_RGBA32);
  SDL_DestroySurface(surface);
  if(!rgb)continue;
  // Treat the top-left pixel as transparent background in procedural sheets.
  // Preserve existing non-background RGB while removing rectangular sprite borders.
  auto* px=static_cast<Uint8*>(rgb->pixels);
  // Generated sheets use the fixed RGB background (8,10,16).
  // Use the exact documented key rather than sampling an arbitrary corner.
  const Uint8 bgR=8,bgG=10,bgB=16;
  for(int y=0;y<rgb->h;++y){
   auto* row=px+y*rgb->pitch;
   for(int x=0;x<rgb->w;++x){
    auto* p=row+x*4;
    p[3]=(p[0]==bgR&&p[1]==bgG&&p[2]==bgB)?0:255;
   }
  }
  std::fprintf(stderr,"RFF: %s %s sprite sheet (%dx%d)\n",generatedFallback?"generated fallback":"loaded artwork",i==0?"enemy":"weapon",rgb->w,rgb->h);
  glGenTextures(1,&spriteTextures[i]);glBindTexture(GL_TEXTURE_2D,spriteTextures[i]);
  glPixelStorei(GL_UNPACK_ALIGNMENT,1);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,rgb->w,rgb->h,0,GL_RGBA,GL_UNSIGNED_BYTE,rgb->pixels);
  SDL_DestroySurface(rgb);
 }
}
void texturedVertex(double x,double h,double y,double u,double v){glTexCoord2d(u,v);vertex(x,h,y);}

// v2.59.296: ONE shared tessellation for roof backing in both normal and
// distance-extended paths. Two triangles cover every owned tile exactly,
// without depending on the roof's decorative mesh or its draw order.
// The underside remains above the vault details and player clearance.
// v2.59.297: use the world's actual ceiling samples for owned-roof
// backing, just as ordinary ceilings do. A hard-coded 1.012 plane could
// disagree with procedural ceiling elevations, leaving roof-boundary
// steps and causing geometry to appear disconnected. Keep a small upward
// offset so the backing remains behind ribs at their nominal height.
// Both in-range and extended-distance callers use this same function.
// v2.59.300: All ceiling meshes sample the SAME grid vertices. This is
// essential at owned-roof / ordinary-corridor transitions: sampling a tile
// from its own side gives different elevations at the very same edge.
// Keep the roof's positive offset separate from the shared height sample.
double continuousCeilingGridHeight(const World& w,int gx,int gy){
 // Preserve the exact pre-cache sample position. All roof ownership and
 // ordinary ceiling triangles must agree at shared grid vertices.
 const auto sample=[&](){
  const double sx=gx>0 ? std::nextafter(double(gx),-INFINITY) : 0.0;
  const double sy=gy>0 ? std::nextafter(double(gy),-INFINITY) : 0.0;
  return w.ceilingHeight(std::clamp(sx,0.0,double(w.width())-0.00001),
                         std::clamp(sy,0.0,double(w.height())-0.00001));
 };
 // Cache only integer vertices in the active world and active frame.
 // Out-of-bounds diagnostics retain the original sampling behavior.
 auto& cache=architecturalQueryCache;
 if(!cache.active||cache.world!=&w||gx<0||gy<0||gx>cache.width||gy>cache.height)
  return sample();
 const size_t i=size_t(gy)*(size_t(cache.width)+1)+size_t(gx);
 if(cache.ceilingGridReady[i]!=cache.frameEpoch){
  cache.ceilingGridHeights[i]=sample();
  cache.ceilingGridReady[i]=cache.frameEpoch;
 }
 return cache.ceilingGridHeights[i];
}
// v2.494: identical shared-grid vertex heights for both ordinary and distant
// ceilings. The original triangles sampled six corners; read each of the four
// shared grid vertices once, keeping the exact winding and UV coordinates.
void emitContinuousCeilingTile(const World& w,int x,int y){
 const double h00=continuousCeilingGridHeight(w,x,y);
 const double h10=continuousCeilingGridHeight(w,x+1,y);
 const double h01=continuousCeilingGridHeight(w,x,y+1);
 const double h11=continuousCeilingGridHeight(w,x+1,y+1);
 texturedVertex(x,h01,y+1,0,1);
 texturedVertex(x+1,h11,y+1,1,1);
 texturedVertex(x+1,h10,y,1,0);
 texturedVertex(x,h01,y+1,0,1);
 texturedVertex(x+1,h10,y,1,0);
 texturedVertex(x,h00,y,0,0);
}
void drawOwnedRoofBackingTile(const World& w,int x,int y,float light,float shade){
 const float intensity=light*shade;
 // v2.59.299: Adjacent owned tiles must sample identical heights at
 // their shared grid vertices. Previously a tile's right/top corner used
 // x+1-epsilon while its neighbor's left/bottom used x+1 exactly. At
 // procedural height transitions that created cracks between triangles.
 // Sample each integer grid vertex consistently from the interior side.
 const auto backingHeight=[&](int gx,int gy){
  return std::max(1.012,continuousCeilingGridHeight(w,gx,gy)+0.012);
 };
 const double h00=backingHeight(x,y);
 const double h10=backingHeight(x+1,y);
 const double h01=backingHeight(x,y+1);
 const double h11=backingHeight(x+1,y+1);
 glColor3f(.18f*intensity,.22f*intensity,.29f*intensity);
 glBegin(GL_TRIANGLES);
 texturedVertex(x,h01,y+1,0,1);
 texturedVertex(x+1,h11,y+1,1,1);
 texturedVertex(x+1,h10,y,1,0);
 texturedVertex(x,h01,y+1,0,1);
 texturedVertex(x+1,h10,y,1,0);
 texturedVertex(x,h00,y,0,0);
 glEnd();
}

void texturedWall(double x1,double y1,double x2,double y2){
 texturedVertex(x1,0,y1,0,1);texturedVertex(x2,0,y2,1,1);
 texturedVertex(x2,1,y2,1,0);texturedVertex(x1,1,y1,0,0);
}
void camera(const Player& p){
 // Coordinate system: world +X right, world +Y mapped to OpenGL -Z.
 // Eye and target define a consistent right-handed view basis, including pitch.
 double fx=std::cos(p.yaw)*std::cos(p.pitch),fy=std::sin(p.yaw)*std::cos(p.pitch),fz=std::sin(p.pitch);
 double forward[3]={fx,fz,-fy};
 double right[3]={-std::sin(p.yaw),0,-std::cos(p.yaw)};
 // Camera right matches the player strafe-right direction.
 double up[3]={-std::cos(p.yaw)*std::sin(p.pitch),std::cos(p.pitch),std::sin(p.yaw)*std::sin(p.pitch)};
 // OpenGL column-major view rotation: rows right, up, -forward.
 double m[16]={right[0],up[0],-forward[0],0,
               right[1],up[1],-forward[1],0,
               right[2],up[2],-forward[2],0,
               0,0,0,1};
 glMultMatrixd(m);glTranslated(-p.x,-(.5+p.elevation),p.y);
}
}
// Fixed 5x7 pixel font for the mission overlay; no external UI dependencies.
const char* glyph(char c){
 static const char* letters[]={
 "01110100011000111111100011000100000", "11110100011111010001100011111000000", "01111100001000010000100000111100000", "11110100011000110001100011111000000", "11111100001111010000100001111100000", "11111100001111010000100001000000000", "01111100001000010111100010111100000", "10001100011111110001100011000100000", "11111001000010000100001001111100000", "00111000100001000010100100110000000", "10001100101110010010100011000100000", "10000100001000010000100001111100000", "10001110111010110101100011000100000", "10001110011010110011100011000100000", "01110100011000110001100010111000000", "11110100011000111110100001000000000", "01110100011000110101100100110100000", "11110100011000111110100101000100000", "01111100000111000001100011111000000", "11111001000010000100001000010000000", "10001100011000110001100010111000000", "10001100011000101010010100010000000", "10001100011010110101101010101000000", "10001100010101000100010101000100000", "10001100010101000100001000010000000", "11111000010001000100010001111100000"};
 static const char* digits[]={"01110100011001110101110010111000000","00100011000010000100001000111000000","11110000010011001000100001111100000","11110000010011000001100011111000000","10010100101111100010000100001000000","11111100001111000001100011111000000","01111100001111010001100010111000000","11111000010001000100010000100000000","01110100010111010001100010111000000","01110100010111100001100011111000000"};
 if(c>='A'&&c<='Z')return letters[c-'A'];if(c>='0'&&c<='9')return digits[c-'0'];
 if(c==':')return "00000001000000000100000000000000000";
 if(c=='/')return "00001000100010001000100001000000000";
 if(c=='-')return "00000000001111100000000000000000000";
 if(c=='.')return "00000000000000000000011000110000000";
 return "00000000000000000000000000000000000";
}
void uiText(const std::string& text,float x,float y,float size){
 glBegin(GL_QUADS);
 for(char c:text){const char* bits=glyph(c);
  for(int row=0;row<7;++row)for(int col=0;col<5;++col)if(bits[row*5+col]=='1'){
   const float px=x+col*size,py=y-row*size;
   glVertex2f(px,py);glVertex2f(px+size*.85f,py);
   glVertex2f(px+size*.85f,py-size*.85f);glVertex2f(px,py-size*.85f);
  }
  x+=size*6;
 }
 glEnd();
}
// v0.9.45: deterministic sector atmosphere; no mutable RNG or extra assets.
struct SectorAtmosphere {float r,g,b,intensity;};
// v2.497: Sector lighting is immutable for each six-by-six tile region.
// Reuse the calculated mood and intensity across every wall, roof, ceiling,
// window and distant backing draw within that sector. The palette is part of
// the key; the bounded table avoids heap allocation in the rendering hot path.
static SectorAtmosphere sectorAtmosphere(int x,int y,int palette){
 struct Entry {unsigned sx=0,sy=0;int palette=0;SectorAtmosphere value{};bool valid=false;};
 static thread_local std::array<Entry,256> cache{};
 const unsigned sx=static_cast<unsigned>(x/6),sy=static_cast<unsigned>(y/6);
 const unsigned key=(sx*73856093u)^(sy*19349663u)^(static_cast<unsigned>(palette)*83492791u);
 Entry& entry=cache[(key^(key>>16))&255u];
 if(entry.valid && entry.sx==sx && entry.sy==sy && entry.palette==palette)return entry.value;
 unsigned h=key;
 h^=h>>13;h*=1274126177u;h^=h>>16;
 const float mood[5][3]={{.57f,.78f,1.32f},{1.30f,.72f,.40f},{.56f,.81f,1.18f},{1.27f,.83f,.42f},{.68f,.77f,1.25f}};
 const int theme=static_cast<int>(h%5u);
 const float intensity=.74f+.26f*float((h>>8)&255u)/255.f;
 entry={sx,sy,palette,{mood[theme][0],mood[theme][1],mood[theme][2],intensity},true};
 return entry.value;
}
static float lampPool(int x,int y){
 // v2.486: Lamp falloff is periodic over a 6x6 tile grid. Previously the
 // hot world renderer evaluated exp() for every visible tile and again for
 // distant ceiling backing. Precompute all 36 exact float samples once.
 // Signed modulo normalization preserves negative tile coordinates.
 static const auto samples=[](){
  std::array<float,36> values{};
  for(int iy=0;iy<6;++iy)for(int ix=0;ix<6;++ix){
   const float dx=float(ix)-2.5f,dy=float(iy)-2.5f;
   values[size_t(iy)*6+ix]=.20f*std::exp(-(dx*dx+dy*dy)*.24f);
  }
  return values;
 }();
 const int ix=(x%6+6)%6,iy=(y%6+6)%6;
 return samples[size_t(iy)*6+ix];
}
// Outdoor designation is authored by the map generator (O = roofless floor).

// A solid corner with two perpendicular open neighbors gets a diagonal
// inset face, inside the solid voxel. Existing square collision remains safe.
void chamferFace(const World& w,int x,int y){
 const bool l=!w.solid(x-1,y),r=!w.solid(x+1,y);
 const bool t=!w.solid(x,y-1),b=!w.solid(x,y+1);
 if(l&&t)texturedWall(x,y+.62,x+.62,y);
 if(r&&t)texturedWall(x+.38,y,x+1,y+.62);
 if(l&&b)texturedWall(x,y+.38,x+.62,y+1);
 if(r&&b)texturedWall(x+.38,y+1,x+1,y+.38);
}
// 0=normal, 1=architectural geometry wireframe overlay, 2=hide base wall backing.
// Diagnostic is intentionally explicit; it never changes generated world data.
static int gArchitectureDiagnosticMode=0;
void setArchitectureDiagnosticMode(int mode){gArchitectureDiagnosticMode=std::clamp(mode,0,2);}
int architectureDiagnosticMode(){return gArchitectureDiagnosticMode;}
// Geometry-path proof: deliberately alters colors BEFORE submitting real wall/ceiling primitives.
// Enabled only for noninteractive captures by RETRO_FPS_GEOMETRY_PROBE.
// It is not an overlay or a postprocessing effect.

void renderScene(const World& w,const Player& p,const Combat& combat,int width,int height,bool paused,bool missionVisible){
 if(width<=0||height<=0)return;
 ArchitecturalFrameScope architecturalFrameScope(w);
 // One animation clock per frame: fixtures, pickups and weapon effects stay phase-locked.
 const unsigned frameTicks=SDL_GetTicks();
 glViewport(0,0,width,height);
 // v1.60: match the clear color to the atmosphere's far-field tint so
 // geometry crossing the far clip does not expose a different blue void.
 const int skyMood=((combat.profile.palette%4)+4)%4;
 const GLfloat skyR=skyMood==0?.038f:skyMood==1?.058f:skyMood==2?.028f:.055f;
 const GLfloat skyG=skyMood==0?.049f:skyMood==1?.039f:skyMood==2?.061f:.044f;
 const GLfloat skyB=skyMood==0?.074f:skyMood==1?.043f:skyMood==2?.077f:.072f;
 // v2.59.301: diagnostic-only clear-color probe. A truly uncovered pixel
 // remains bright magenta; dark stone, intentional shadows, and surfaces
 // submitted by GL do not. Never enabled during ordinary gameplay.
 const char* voidProbe=std::getenv("RETRO_FPS_VOID_PROBE");
 const bool probeUncoveredPixels=voidProbe && voidProbe[0]=='1' && voidProbe[1]=='\0';
 if(probeUncoveredPixels)glClearColor(1.f,0.f,1.f,1.f);
 else glClearColor(skyR,skyG,skyB,1.f);
 glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);
 // Fixed-function distance fog gives each generated palette a deeper retro mood.
 const int mood=((combat.profile.palette%4)+4)%4;
 const GLfloat fogTint[4]={
  mood==0?.038f:mood==1?.058f:mood==2?.028f:.055f,
  mood==0?.049f:mood==1?.039f:mood==2?.061f:.044f,
  mood==0?.074f:mood==1?.043f:mood==2?.077f:.072f,1.f};
 glEnable(GL_FOG);glFogi(GL_FOG_MODE,GL_LINEAR);glFogfv(GL_FOG_COLOR,fogTint);
 // v1.60: keep the 36-unit visibility radius readable. Previously fog
 // reached full opacity at 30 units, hiding roof geometry still drawn
 // inside the 36-unit tile range and its extended roof-anchor boundary.
 // Retain retro distance haze without turning the far nave into a flat wall.
 constexpr GLfloat kAtmosphereStart=16.f;
 constexpr GLfloat kAtmosphereEnd=48.f;
 glFogf(GL_FOG_START,kAtmosphereStart);
 glFogf(GL_FOG_END,kAtmosphereEnd);

 glMatrixMode(GL_PROJECTION);glLoadIdentity();
 const double nearPlane = 0.05;
 const double topPlane = nearPlane * std::tan(75.0 * PI / 360.0);
 const double rightPlane = topPlane * double(width) / double(height);
 glFrustum(-rightPlane, rightPlane, -topPlane, topPlane, nearPlane, 100.0);
 glMatrixMode(GL_MODELVIEW);glLoadIdentity();camera(p);
 prepareMaterials(combat.profile.palette);
 loadGeneratedMaterials();
 loadSpriteSheets("assets/generated");
 // Visibility-radius rejection before expensive per-tile GL submissions.
 // The fog is fully saturated beyond 30 world units; 36 leaves a safety margin.
 constexpr double visibleRadius=36.0;
 constexpr double visibleRadiusSquared=visibleRadius*visibleRadius;
 // v0.9.88: physically stacked, independently indexed upper deck.
 // The prototype draws the second layer, including a central open atrium.
 // Gameplay traversal between layers is not enabled in this release.
 if(w.upperFloor.present()){
  const double base=MultiFloor::deck;
  // v2.448: the upper deck previously scanned the entire world on every
  // frame. Restrict iteration to the same 36-unit visibility disk used by
  // its old per-tile test; use squared distances to avoid repeated sqrt.
  const int upperMinX=std::max(1,int(std::floor(p.x-visibleRadius-1.0)));
  const int upperMaxX=std::min(w.width()-1,int(std::ceil(p.x+visibleRadius+1.0)));
  const int upperMinY=std::max(1,int(std::floor(p.y-visibleRadius-1.0)));
  const int upperMaxY=std::min(w.height()-1,int(std::ceil(p.y+visibleRadius+1.0)));
  // v2.470: One immediate-mode batch for all visible upper-deck faces.
  // Colors may change within GL_QUADS; geometry and winding are unchanged.
  glDisable(GL_TEXTURE_2D);
  glBegin(GL_QUADS);
  for(int uy=upperMinY;uy<upperMaxY;++uy)for(int ux=upperMinX;ux<upperMaxX;++ux){
   const double upperDx=ux+.5-p.x,upperDy=uy+.5-p.y;
   if(upperDx*upperDx+upperDy*upperDy>visibleRadiusSquared)continue;
   const char tile=w.upperFloor.tile(ux,uy);
   if(tile=='.'||tile=='T'||tile=='B'||MultiFloor::stair(tile)){
    glColor3f(.33f,.38f,.43f);
    const double left=MultiFloor::stair(tile)?w.upperFloor.surface(ux+.0001,uy+.5):base;
    const double right=MultiFloor::stair(tile)?w.upperFloor.surface(ux+.9999,uy+.5):base;
    vertex(ux,left,uy);vertex(ux+1,right,uy);vertex(ux+1,right,uy+1);vertex(ux,left,uy+1);
    // Visible deck underside is also the ceiling of the lower space.
    glColor3f(.20f,.24f,.28f);
    vertex(ux,left-.12,uy+1);vertex(ux+1,right-.12,uy+1);
    vertex(ux+1,right-.12,uy);vertex(ux,left-.12,uy);
   }else if(tile=='#'){
    // v2.495: sample each cardinal neighbor once and reuse for all faces.
    // The former 3x3 traversal sampled four cardinal cells and then
    // sampled them again for the actual wall emission.
    const bool upperWest=w.upperFloor.tile(ux-1,uy)!='#';
    const bool upperEast=w.upperFloor.tile(ux+1,uy)!='#';
    const bool upperNorth=w.upperFloor.tile(ux,uy-1)!='#';
    const bool upperSouth=w.upperFloor.tile(ux,uy+1)!='#';
    if(upperWest||upperEast||upperNorth||upperSouth){glColor3f(.42f,.44f,.49f);
     if(upperWest){
      vertex(ux,base,uy);vertex(ux,base+1.,uy);vertex(ux,base+1.,uy+1);vertex(ux,base,uy+1);}
     if(upperEast){
      vertex(ux+1,base,uy+1);vertex(ux+1,base+1.,uy+1);vertex(ux+1,base+1.,uy);vertex(ux+1,base,uy);}
     if(upperNorth){
      vertex(ux+1,base,uy);vertex(ux+1,base+1.,uy);vertex(ux,base+1.,uy);vertex(ux,base,uy);}
     if(upperSouth){
      vertex(ux,base,uy+1);vertex(ux,base+1.,uy+1);vertex(ux+1,base+1.,uy+1);vertex(ux+1,base,uy+1);}
     }
   }
  }
   glEnd();
 }

 // v1.57: resolve roof ownership once per render pass, not once per
 // visible tile. Previously each tile repeated a complete 9/7/5 footprint
 // eligibility scan and up to 81 nested dominance checks. This lookup is
 // scoped to the current World/render call: no stale data across new maps.
 const int roofWidth=w.width(),roofHeight=w.height();
 // v2.469: Roof ownership is determined by the map, not by the camera.
 // Retain it between frames instead of rescanning every 9/7/5 roof footprint.
 // Compare exact row contents to detect runtime edits and regeneration.
 // String equality can use optimized bulk comparison rather than serial hashing.
 // Diagnostic modes use the same ownership map.
 static const World* cachedRoofWorld=nullptr;
 static int cachedRoofWidth=-1,cachedRoofHeight=-1;
 static decltype(w.rows) cachedRoofRows;
 static std::vector<unsigned char> cachedRoofOwnership;
 const bool roofCacheHit=cachedRoofWorld==&w && cachedRoofWidth==roofWidth &&
   cachedRoofHeight==roofHeight && cachedRoofRows==w.rows &&
   cachedRoofOwnership.size()==static_cast<size_t>(roofWidth)*roofHeight;
 if(!roofCacheHit){
  cachedRoofOwnership.assign(static_cast<size_t>(roofWidth)*roofHeight,0);
  for(int size : {9,7,5}){
   const int radius=size/2;
   for(int cy=radius;cy+radius<roofHeight;cy+=size)
    for(int cx=radius;cx+radius<roofWidth;cx+=size){
     if(!canDrawRoofAt(w,cx,cy,size))continue;
     bool overlaps=false;
     for(int oy=-radius;oy<=radius && !overlaps;++oy)
      for(int ox=-radius;ox<=radius;++ox)
       if(cachedRoofOwnership[static_cast<size_t>(cy+oy)*roofWidth+cx+ox]!=0){overlaps=true;break;}
     if(overlaps)continue;
     for(int oy=-radius;oy<=radius;++oy)
      for(int ox=-radius;ox<=radius;++ox){
       const int tx=cx+ox,ty=cy+oy;
       cachedRoofOwnership[static_cast<size_t>(ty)*roofWidth+tx]=static_cast<unsigned char>(size);
      }
    }
  }
  cachedRoofWorld=&w;
  cachedRoofWidth=roofWidth;
  cachedRoofHeight=roofHeight;
  cachedRoofRows=w.rows;
 }
 const auto& resolvedRoof=cachedRoofOwnership;
 // v2.492: A single visible roof spans 25, 49, or 81 backing tiles.
 // Cache its camera/footprint intersection ONCE per frame at the roof anchor
 // instead of repeating four clamps and multiple multiplications per tile.
 // Ownership is already resolved above and the camera changes each frame.
 // v2.494: use generation stamps instead of clearing the full map-sized
 // anchor-visibility buffer every frame. Only actual roof anchors are touched.
 static std::vector<unsigned> roofAnchorVisibilityStamp;
 static std::vector<unsigned char> roofAnchorVisibilityValue;
 static unsigned roofVisibilityGeneration=0;
 const size_t roofAnchorSlots=static_cast<size_t>(roofWidth)*roofHeight;
 if(roofAnchorVisibilityStamp.size()!=roofAnchorSlots){
  roofAnchorVisibilityStamp.assign(roofAnchorSlots,0);
  roofAnchorVisibilityValue.assign(roofAnchorSlots,0);
 }
 if(++roofVisibilityGeneration==0){
  std::fill(roofAnchorVisibilityStamp.begin(),roofAnchorVisibilityStamp.end(),0);
  roofVisibilityGeneration=1;
 }
 auto roofFootprintIntersectsView=[&](int tx,int ty,int owner)->bool{
  if(owner<=0)return false;
  const int ax=(tx/owner)*owner+owner/2;
  const int ay=(ty/owner)*owner+owner/2;
  const size_t anchorIndex=static_cast<size_t>(ay)*roofWidth+ax;
  if(roofAnchorVisibilityStamp[anchorIndex]==roofVisibilityGeneration)
   return roofAnchorVisibilityValue[anchorIndex]!=0;
  const double minX=double(ax-owner/2),minY=double(ay-owner/2);
  const double nearX=std::clamp(p.x,minX,minX+owner);
  const double nearY=std::clamp(p.y,minY,minY+owner);
  const double ddx=nearX-p.x,ddy=nearY-p.y;
  const bool visible=ddx*ddx+ddy*ddy<=visibleRadiusSquared;
  roofAnchorVisibilityStamp[anchorIndex]=roofVisibilityGeneration;
  roofAnchorVisibilityValue[anchorIndex]=visible?1:0;
  return visible;
 };
 // v2.59.309: capture-only tile-coverage audit of the actual world renderer.
 // Report ownership, enclosure and the exact ceiling submission branch.
 // This does NOT equate these grid tiles with sector-demo room IDs; the
 // independent sector camera-ray probe remains a separate hypothesis.
 const char* tileAuditEnv=std::getenv("RETRO_FPS_ROOF_TILE_AUDIT");
 if(tileAuditEnv && std::strcmp(tileAuditEnv,"1")==0){
  unsigned ownedNear=0,flatNear=0,ownedFar=0,flatFar=0,notSubmitted=0,outdoorCount=0,solidCount=0;
  for(int ty=0;ty<roofHeight;++ty)for(int tx=0;tx<roofWidth;++tx){
   const int owner=resolvedRoof[static_cast<size_t>(ty)*roofWidth+tx];
   const bool outside=outdoor(w,tx,ty),solid=w.solid(tx,ty);
   const double dx=tx+.5-p.x,dy=ty+.5-p.y,d2=dx*dx+dy*dy;
   const bool withinNearRadius=d2<=visibleRadiusSquared;
   const int anchorX=owner>0?(tx/owner)*owner+owner/2:tx;
   const int anchorY=owner>0?(ty/owner)*owner+owner/2:ty;
   const double minX=double(anchorX-owner/2),minY=double(anchorY-owner/2);
   const double closestX=std::clamp(p.x,minX,minX+owner);
   const double closestY=std::clamp(p.y,minY,minY+owner);
   const bool farOwned=owner>0 && (closestX-p.x)*(closestX-p.x)+(closestY-p.y)*(closestY-p.y)<=visibleRadiusSquared;
   const bool farFlat=owner==0 && d2<=(visibleRadius+9.0)*(visibleRadius+9.0);
   const char* branch=outside?"outdoor":solid?"solid":withinNearRadius?(owner>0?"owned_near":"flat_near"):(farOwned?"owned_far":farFlat?"flat_far":"not_submitted");
   if(outside)++outdoorCount;else if(solid)++solidCount;
   else if(withinNearRadius){if(owner>0)++ownedNear;else ++flatNear;}
   else if(farOwned)++ownedFar;else if(farFlat)++flatFar;else ++notSubmitted;
   // Keep the log bounded and deterministic: audit the 17x17 tile region
   // around the camera, plus an aggregate for the complete world.
   if(std::abs(tx-int(std::floor(p.x)))<=8 && std::abs(ty-int(std::floor(p.y)))<=8)
    std::fprintf(stderr,"ROOF_TILE_AUDIT: x=%d y=%d owner=%d outdoor=%d solid=%d branch=%s distance2=%.3f\n",tx,ty,owner,int(outside),int(solid),branch,d2);
  }
  std::fprintf(stderr,"ROOF_TILE_SUMMARY: owned_near=%u flat_near=%u owned_far=%u flat_far=%u not_submitted=%u outdoor=%u solid=%u\n",ownedNear,flatNear,ownedFar,flatFar,notSubmitted,outdoorCount,solidCount);
 }
 // v2.447: bound the expensive world draw loop to the camera's actual
 // potential visibility region. The previous version scanned EVERY map tile
 // each frame, even though the normal radius is 36 and the distant ceiling
 // radius is 45. A generous 55-tile margin also contains the full 9x9
 // roof footprint when its nearest corner intersects the visibility circle.
 // Preserve the full-world roof ownership prepass above: changing that
 // prepass could alter roof priority and introduce missing ceiling patches.
 // v2.475: The farthest ordinary ceiling sample is at radius 36+9=45.
 // A 9x9 owned roof can intersect the 36-tile visibility circle when its
 // center is at most 36+sqrt(2)*4.5 (<43) tiles away; backing tiles
 // within that footprint are at most 36+9*sqrt(2) (<49) tiles away.
 // Keep the original 55-tile conservative square for roof backing, but
 // skip whole scan rows whose closest point is beyond that maximum reach.
 // This preserves every candidate for both roof backing and flat ceilings.
 constexpr int kWorldDrawMargin=55;
 constexpr double kMaxRoofBackingReach=visibleRadius+9.0*1.4142135623730951;
 constexpr double kMaxRoofBackingReachSquared=kMaxRoofBackingReach*kMaxRoofBackingReach;
 // v2.480: The camera orientation is constant throughout a frame. Compute
 // its direction once instead of calling sin/cos for every candidate tile.
 const double viewForwardX=std::cos(p.yaw);
 const double viewForwardY=std::sin(p.yaw);
 const ArchitecturalDetailView detailView(topPlane/nearPlane,double(width)/double(height),p.pitch);
 // v2.486: diagnostic flags are invariant for this render call. The former
 // per-tile getenv/strcmp path was invoked thousands of times per frame.
 const int frameGeometryProbeMode=geometryProbeMode();
 const bool preserveAllOrnaments=gArchitectureDiagnosticMode!=0 || frameGeometryProbeMode!=0;
 const int drawMinX=std::max(0,int(std::floor(p.x))-kWorldDrawMargin);
 const int drawMaxX=std::min(w.width(),int(std::floor(p.x))+kWorldDrawMargin+1);
 const int drawMinY=std::max(0,int(std::floor(p.y))-kWorldDrawMargin);
 const int drawMaxY=std::min(w.height(),int(std::floor(p.y))+kWorldDrawMargin+1);
 for(int y=drawMinY;y<drawMaxY;++y){
  const double rowOffset=double(y)+.5-p.y;
  if(rowOffset*rowOffset>kMaxRoofBackingReachSquared)continue;
  const double maxXOffset=std::sqrt(kMaxRoofBackingReachSquared-rowOffset*rowOffset);
  const int rowMinX=std::max(drawMinX,int(std::ceil(p.x-.5-maxXOffset)));
  const int rowMaxX=std::min(drawMaxX,int(std::floor(p.x-.5+maxXOffset))+1);
  for(int x=rowMinX;x<rowMaxX;++x){
  const double dx=double(x)+.5-p.x,dy=double(y)+.5-p.y;
  // v1.58: a chamber roof is emitted only at its anchor tile. The
  // anchor can be outside the ordinary tile visibility radius even while
  // the roof's nearest corner is visible. Keep that anchor alive within
  // the roof's circumscribed reach; otherwise the entire chamber roof
  // disappears abruptly at the culling boundary (a visible black gap).
  const double distanceSquared=dx*dx+dy*dy;
  // Cull only repeated ornament outside the expanded camera view. The
  // projected frustum includes overhead detail and widens with pitch;
  // nearby detail and diagnostic geometry always remain available.
  const double cameraForwardDot=dx*viewForwardX+dy*viewForwardY;
  const double cameraLateralDot=-dx*viewForwardY+dy*viewForwardX;
  const auto ornamentVisible=[&](CathedralOrnament ornament){
   return detailView.ornamentVisible(ornament,cameraForwardDot,cameraLateralDot,
                                     distanceSquared,preserveAllOrnaments);
  };
  if(distanceSquared>visibleRadiusSquared){
   const int owned=resolvedRoof[static_cast<size_t>(y)*roofWidth+x];
   const bool roofAnchor=(owned==9 && x%9==4 && y%9==4) ||
                         (owned==7 && x%7==3 && y%7==3) ||
                         (owned==5 && x%5==2 && y%5==2);
   // v2.59.295: test the actual square roof footprint, not the distance
   // to a center point plus an approximate circumscribed radius.  The
   // nearest point on the 5/7/9-tile footprint determines whether any
   // portion can be within the normal tile draw distance.  This is shared
   // by the complete roof mesh and all of its distant backing tiles.
   // v2.59.294: a roof is a single visibility unit.  The old per-tile
   // range check could discard backing at the far edge of an otherwise
   // visible roof, leaving an untextured rectangular hole.  Use the SAME
   // footprint intersection for the backing as for roof geometry.
   // Ownership footprints are aligned to the size-sized anchor grid above.
   // v2.495: non-owned distant tiles cannot belong to a roof footprint.
   // Avoid the roof anchor lookup entirely for ordinary corridor ceilings.
   // v2.496: test indoor ownership before the more expensive footprint
   // intersection. Outdoor roof owners cannot contribute backing geometry.
   const bool roofFootprintVisible=owned!=0 && roofFootprintIntersectsView(x,y,owned);
   const bool distantIndoor=!outdoor(w,x,y);
   // v2.59.293: roof ownership suppresses the ordinary flat ceiling even
   // when its tile is beyond the normal draw radius.  Keep the owned roof
   // underlay alive whenever the owning roof footprint intersects view;
   // otherwise a visible chamber edge can become a black rectangle while
   // its central roof is still being rendered.  Emit *only* the ceiling
   // underlay, never distant floors, props or walls.
   if(roofFootprintVisible && distantIndoor){
    const int roofMaterial=architecturalMaterial(w,x,y,combat.profile.palette);
    const auto roofAtmosphere=sectorAtmosphere(x,y,combat.profile.palette);
    const float roofLight=roofAtmosphere.intensity+lampPool(x,y);
    const float underlayShade=.92f+.08f*float(fixtureHash(x,y,combat.profile.palette)&3u)/3.0f;
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D,materialTextures[roofMaterial*3+2]);
    drawOwnedRoofBackingTile(w,x,y,roofLight,underlayShade);
   }
   // v2.59.307: ordinary interior ceilings must not terminate at the
   // decorative roof's visibility radius. The older distant-tile branch
   // extended only OWNED vault backing; an adjacent non-owned corridor
   // ceiling vanished at exactly 36 tiles, producing a rectangular depth
   // hole in upward views. Continue the same shared-grid ceiling mesh for
   // nearby distant interior tiles. Never cover outdoor tiles or doorways
   // with a vertical slab; this emits only horizontal ceiling triangles.
   constexpr double ceilingCoverageRadius=visibleRadius+9.0;
   if(owned==0 && distantIndoor && !w.solid(x,y) &&
      distanceSquared<=ceilingCoverageRadius*ceilingCoverageRadius){
    const int ceilingMaterial=architecturalMaterial(w,x,y,combat.profile.palette);
    const auto ceilingAtmosphere=sectorAtmosphere(x,y,combat.profile.palette);
    const float ceilingLight=ceilingAtmosphere.intensity+lampPool(x,y);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D,materialTextures[ceilingMaterial*3+2]);
    glColor3f(.49f*ceilingLight,.49f*ceilingLight,.49f*ceilingLight);
    glBegin(GL_TRIANGLES);
    emitContinuousCeilingTile(w,x,y);
    glEnd();
   }
   if(!roofAnchor || !roofFootprintVisible)continue;
   // v1.59: the visibility extension belongs to the ROOF, not the floor tile.
   // Rendering the entire tile here introduced isolated floor squares,
   // wall props, and other geometry outside the normal view distance.
   // Draw only the complete roof at this anchor, with the same light
   // calculation used by the in-range chamber path, then skip the tile.
   const auto roofAtmosphere=sectorAtmosphere(x,y,combat.profile.palette);
   const float roofLight=roofAtmosphere.intensity+lampPool(x,y);
   if(owned==9)drawMonumentalCathedral(w,x,y,combat.profile.palette,roofLight);
   else if(owned==7)drawMonumentalArcade(w,x,y,combat.profile.palette,roofLight);
   else if(owned==5)drawGrandRoofSpan(w,x,y,combat.profile.palette,roofLight);
   continue;
  }
  if(w.rows[y][x]=='W'){drawWindowSector(w,x,y);continue;}
  if(w.solid(x,y)){
  // v2.452: reuse the four adjacent wall occupancy flags across all
  // base-wall, chamfer, coursing and decorative passes for this tile.
  // These are immutable for the duration of one render traversal.
  const bool wallWest=w.solid(x-1,y),wallEast=w.solid(x+1,y);
  const bool wallNorth=w.solid(x,y-1),wallSouth=w.solid(x,y+1);
   const float distanceShade = .68f + .32f * float((x * 17 + y * 11) % 7) / 6.f;
   const float light=combat.profile.lighting=="dim"?.72f:combat.profile.lighting=="bright"?1.22f:1.f;
   // v2.482: enclosed wall cells have no outward-facing opaque faces or
   // chamfer caps. Keep structural superstructures and roof ownership later
   // in the pass; only suppress the empty base-masonry GL submission.
   const bool wallHasExposedFace=!(wallWest&&wallEast&&wallNorth&&wallSouth);
   // v2.480: distanceSquared already uses the same tile-center offsets.
   const double distance=std::sqrt(distanceSquared);
   const float localGlow=0.16f*std::exp(-float(distance)*.20f);
   const float flicker=1.f; // stable material lighting; no per-frame shimmer
   const float shade = (.22f + float((x*17+y*11)%9)*.026f + localGlow) * distanceShade * light * flicker;
   // Alternate wall material tint by sector, preserving collision geometry.
   const int zone=wallZone(w,x,y);
   const int material=architecturalWallMaterial(w,x,y,combat.profile.palette);
   const auto atmosphere=sectorAtmosphere(x,y,combat.profile.palette);
   // v2.495: only the opaque base wall uses this procedural point-light
   // sample. Enclosed walls and F9 backing diagnostics emit no base wall.
   const bool emitOpaqueWallBacking=gArchitectureDiagnosticMode!=2 && wallHasExposedFace;
   const int wallProbeMode=frameGeometryProbeMode;
   const auto pointLight=emitOpaqueWallBacking && wallProbeMode!=1
      ? ProceduralLighting::sample(float(x)+.5f,float(y)+.5f,unsigned(combat.profile.palette))
      : decltype(ProceduralLighting::sample(0.f,0.f,0u)){1.f,1.f,1.f};
   const float sectorLight = atmosphere.intensity + lampPool(x,y);
   // v1.76: ordinary wall backing receives a positive depth bias.
   // Architectural relief remains unmodified and wins close depth ties.
   if(emitOpaqueWallBacking){
   glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(1.f,1.f);
   glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,materialTextures[material*3]);
   if(wallProbeMode==1){
    // Real opaque wall faces, NOT a screen-space patch. Untextured cyan is
    // intentionally unmistakable, and leaves all geometry/depth unchanged.
    glDisable(GL_TEXTURE_2D);glColor3f(0.f,1.f,1.f);
   }else{
    glColor3f(shade*sectorLight*pointLight.r*atmosphere.r * (material == 1 ? 1.2f : 1.f),
              shade*sectorLight*pointLight.g*atmosphere.g * (material == 2 ? 1.06f : .76f),
              shade*sectorLight*pointLight.b*atmosphere.b * (material == 0 ? 1.48f : 1.04f));
   }
   glBegin(GL_QUADS);
   if(!wallWest)texturedWall(x,y+(!wallNorth?.62:0),x,y+1-(!wallSouth?.62:0));
   if(!wallEast)texturedWall(x+1,y+1-(!wallSouth?.62:0),x+1,y+(!wallNorth?.62:0));
   if(!wallNorth)texturedWall(x+1-(!wallEast?.62:0),y,x+(!wallWest?.62:0),y);
   if(!wallSouth)texturedWall(x+(!wallWest?.62:0),y+1,x+1-(!wallEast?.62:0),y+1);
   chamferFace(w,x,y);
   glEnd();glDisable(GL_POLYGON_OFFSET_FILL);glDisable(GL_ALPHA_TEST);glDisable(GL_TEXTURE_2D);
   } // F9 diagnostic: remove base opaque wall backing, retain architectural layers
   // v0.9.69: diagonal chamfers cut into a solid tile. Their exposed
   // triangular footprints require a floor, or the camera sees the void.
   // Fill each triangle at ground height with the same material as the
   // neighboring floor. Geometry shares exact chamfer endpoints.
   const bool left=!wallWest,right=!wallEast;
   const bool top=!wallNorth,bottom=!wallSouth;
   if(wallHasExposedFace && (left||right)&&(top||bottom)){
    const int capMaterial=architecturalMaterial(w,x,y,combat.profile.palette);
    glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,materialTextures[capMaterial*3+1]);
    glColor3f(.93f*sectorLight*atmosphere.r,.93f*sectorLight*atmosphere.g,.93f*sectorLight*atmosphere.b);
    glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(-2.f,-2.f);
    glBegin(GL_TRIANGLES);
    if(left&&top){texturedVertex(x,0,y,0,0);texturedVertex(x,0,y+.62,0,.62);texturedVertex(x+.62,0,y,.62,0);}
    if(right&&top){texturedVertex(x+1,0,y,1,0);texturedVertex(x+.38,0,y,.38,0);texturedVertex(x+1,0,y+.62,1,.62);}
    if(left&&bottom){texturedVertex(x,0,y+1,0,1);texturedVertex(x+.62,0,y+1,.62,1);texturedVertex(x,0,y+.38,0,.38);}
    if(right&&bottom){texturedVertex(x+1,0,y+1,1,1);texturedVertex(x+1,0,y+.38,1,.38);texturedVertex(x+.38,0,y+1,.38,1);}
    glEnd();
    // v0.9.70: a matching ceiling soffit caps each diagonal chamfer.
    // Unlike the previous version, the angled wall has both floor AND
    // ceiling geometry; it cannot reveal the void at either junction.
    glBindTexture(GL_TEXTURE_2D,materialTextures[capMaterial*3+2]);
    glBegin(GL_TRIANGLES);
    if(left&&top){texturedVertex(x,1,y,0,0);texturedVertex(x+.62,1,y,.62,0);texturedVertex(x,1,y+.62,0,.62);}
    if(right&&top){texturedVertex(x+1,1,y,1,0);texturedVertex(x+1,1,y+.62,1,.62);texturedVertex(x+.38,1,y,.38,0);}
    if(left&&bottom){texturedVertex(x,1,y+1,0,1);texturedVertex(x,1,y+.38,0,.38);texturedVertex(x+.62,1,y+1,.62,1);}
    if(right&&bottom){texturedVertex(x+1,1,y+1,1,1);texturedVertex(x+.38,1,y+1,.38,1);texturedVertex(x+1,1,y+.38,1,.38);}
    glEnd();glDisable(GL_POLYGON_OFFSET_FILL);glDisable(GL_TEXTURE_2D);
   }
   // v2.465: the eleven wall-etching passes previously opened GL line batches
   // even when all four faces were hidden inside solid neighbors. Suppress
   // those empty batches. Also avoid distant micro-etching while retaining
   // opaque masonry, structural architecture and diagnostic visibility.
   // All vertex positions and colors inside the enabled pass are unchanged.
   // v2.481: only emit micro-etching on wall faces potentially facing the
   // camera. Preserve every exposed face nearby and in diagnostic modes;
   // the shared policy also guards the projecting lines at grazing angles.
   // This does NOT cull solid wall faces or collision/portal geometry.
   const auto etchingFaceVisible=[&](double outwardCameraDistance){
    return ArchitecturalDetailView::etchingFaceVisible(outwardCameraDistance,
                                                      distanceSquared,preserveAllOrnaments);
   };
   const bool etchWest=!wallWest && etchingFaceVisible(double(x)-p.x);
   const bool etchEast=!wallEast && etchingFaceVisible(p.x-double(x+1));
   const bool etchNorth=!wallNorth && etchingFaceVisible(double(y)-p.y);
   const bool etchSouth=!wallSouth && etchingFaceVisible(p.y-double(y+1));
   const bool anyEtchFace=etchWest||etchEast||etchNorth||etchSouth;
   if(wallHasExposedFace && anyEtchFace && ornamentVisible(CathedralOrnament::WallEtching)){
   // v2.472: one immediate-mode line batch for five consecutive masonry passes.
   // glColor3f inside glBegin(GL_LINES) is legal; no texture or width state changes.
   glBegin(GL_LINES);
   // Theme-driven geometric material detailing on exposed walls.
   // All patterns are geometry, so they need no downloaded texture files.
   glColor3f(shade*.70f,shade*.77f,shade*.83f);
   
   const int pattern=combat.profile.palette%3;
   for(int k=1;k<= (pattern==2?4:2);++k){
    const double t=double(k)/(pattern==2?5.0:3.0);
    if(pattern==0 && k>1)continue;
    if(etchWest){vertex(x-.002,.06,y+t);vertex(x-.002,.94,y+t);}
    if(etchEast){vertex(x+1.002,.06,y+t);vertex(x+1.002,.94,y+t);}
    if(etchNorth){vertex(x+t,.06,y-.002);vertex(x+t,.94,y-.002);}
    if(etchSouth){vertex(x+t,.06,y+1.002);vertex(x+t,.94,y+1.002);}
   }
   
   // Geometry-derived masonry seams and trim bands (no external textures required).
   // Only draw on exposed wall faces; prevent z-fighting with a small offset.
   glColor3f(shade*.48f,shade*.52f,shade*.57f);
   
   for(int band=1;band<=3;++band){
    double h=band*.25;
    if(etchWest){vertex(x-.001,h,y);vertex(x-.001,h,y+1);}
    if(etchEast){vertex(x+1.001,h,y);vertex(x+1.001,h,y+1);}
    if(etchNorth){vertex(x,h,y-.001);vertex(x+1,h,y-.001);}
    if(etchSouth){vertex(x,h,y+1.001);vertex(x+1,h,y+1.001);}
   }
   
   // v2.59.78: Deep horizontal wall coursing. Exposed solid wall faces only; no doorway fill geometry.
   glColor3f(shade*.28f,shade*.31f,shade*.35f);  for(int i=1;i<6;++i){double h=i/6.0; if(etchWest){vertex(x-.004,h,y+.06);vertex(x-.004,h,y+.94);} if(etchEast){vertex(x+1.004,h,y+.06);vertex(x+1.004,h,y+.94);} if(etchNorth){vertex(x+.06,h,y-.004);vertex(x+.94,h,y-.004);} if(etchSouth){vertex(x+.06,h,y+1.004);vertex(x+.94,h,y+1.004);}} 
   // v2.59.79: Staggered ashlar joints. Exposed solid wall faces only; no doorway fill geometry.
   glColor3f(shade*.30f,shade*.34f,shade*.39f);  for(int i=0;i<5;++i){double h0=i/5.0,h1=(i+1)/5.0, t=((i+x+y)&1)?.32:.68; if(etchWest){vertex(x-.005,h0,y+t);vertex(x-.005,h1,y+t);} if(etchEast){vertex(x+1.005,h0,y+t);vertex(x+1.005,h1,y+t);} if(etchNorth){vertex(x+t,h0,y-.005);vertex(x+t,h1,y-.005);} if(etchSouth){vertex(x+t,h0,y+1.005);vertex(x+t,h1,y+1.005);}} 
   // v2.59.80: Raised stone-block upper highlights. Exposed solid wall faces only; no doorway fill geometry.
   glColor3f(shade*.78f,shade*.72f,shade*.62f);  for(int i=1;i<5;++i){double h=i/5.0+.009; if(etchWest){vertex(x-.006,h,y+.10);vertex(x-.006,h,y+.90);} if(etchEast){vertex(x+1.006,h,y+.10);vertex(x+1.006,h,y+.90);} if(etchNorth){vertex(x+.10,h,y-.006);vertex(x+.90,h,y-.006);} if(etchSouth){vertex(x+.10,h,y+1.006);vertex(x+.90,h,y+1.006);}} 
   glEnd();
   // v2.59.81: Deep pilaster vertical silhouette. Exposed solid wall faces only; no doorway fill geometry.
   glColor3f(shade*.18f,shade*.22f,shade*.28f); glLineWidth(3.f); glBegin(GL_LINES); if(etchWest){vertex(x-.008,.04,y+.12);vertex(x-.008,.96,y+.12);vertex(x-.008,.04,y+.88);vertex(x-.008,.96,y+.88);} if(etchEast){vertex(x+1.008,.04,y+.12);vertex(x+1.008,.96,y+.12);vertex(x+1.008,.04,y+.88);vertex(x+1.008,.96,y+.88);} if(etchNorth){vertex(x+.12,.04,y-.008);vertex(x+.12,.96,y-.008);vertex(x+.88,.04,y-.008);vertex(x+.88,.96,y-.008);} if(etchSouth){vertex(x+.12,.04,y+1.008);vertex(x+.12,.96,y+1.008);vertex(x+.88,.04,y+1.008);vertex(x+.88,.96,y+1.008);} glEnd();glLineWidth(1.f);
   // v2.59.83: Wall base plinth shadows. Exposed solid wall faces only; no doorway fill geometry.
   glColor3f(shade*.16f,shade*.20f,shade*.26f);glLineWidth(4.f);glBegin(GL_LINES);if(etchWest){vertex(x-.010,.085,y+.05);vertex(x-.010,.085,y+.95);}if(etchEast){vertex(x+1.010,.085,y+.05);vertex(x+1.010,.085,y+.95);}if(etchNorth){vertex(x+.05,.085,y-.010);vertex(x+.95,.085,y-.010);}if(etchSouth){vertex(x+.05,.085,y+1.010);vertex(x+.95,.085,y+1.010);}glEnd();glLineWidth(1.f);
   // v2.59.84: Wall base plinth highlights. Exposed solid wall faces only; no doorway fill geometry.
   glColor3f(shade*.67f,shade*.57f,shade*.43f);glLineWidth(2.f);glBegin(GL_LINES);if(etchWest){vertex(x-.011,.11,y+.05);vertex(x-.011,.11,y+.95);}if(etchEast){vertex(x+1.011,.11,y+.05);vertex(x+1.011,.11,y+.95);}if(etchNorth){vertex(x+.05,.11,y-.011);vertex(x+.95,.11,y-.011);}if(etchSouth){vertex(x+.05,.11,y+1.011);vertex(x+.95,.11,y+1.011);}glEnd();glLineWidth(1.f);
   // v2.59.85: Vault-height dark cornice shadow. Exposed solid wall faces only; no doorway fill geometry.
   glColor3f(shade*.17f,shade*.21f,shade*.30f);glLineWidth(4.f);glBegin(GL_LINES);if(etchWest){vertex(x-.012,.90,y+.05);vertex(x-.012,.90,y+.95);}if(etchEast){vertex(x+1.012,.90,y+.05);vertex(x+1.012,.90,y+.95);}if(etchNorth){vertex(x+.05,.90,y-.012);vertex(x+.95,.90,y-.012);}if(etchSouth){vertex(x+.05,.90,y+1.012);vertex(x+.95,.90,y+1.012);}glEnd();glLineWidth(1.f);
   // v2.59.86: Vault-height warm cornice rim. Exposed solid wall faces only; no doorway fill geometry.
   glColor3f(shade*.83f,shade*.64f,shade*.44f);glLineWidth(2.f);glBegin(GL_LINES);if(etchWest){vertex(x-.013,.93,y+.05);vertex(x-.013,.93,y+.95);}if(etchEast){vertex(x+1.013,.93,y+.05);vertex(x+1.013,.93,y+.95);}if(etchNorth){vertex(x+.05,.93,y-.013);vertex(x+.95,.93,y-.013);}if(etchSouth){vertex(x+.05,.93,y+1.013);vertex(x+.95,.93,y+1.013);}glEnd();glLineWidth(1.f);
   // v2.485: batch default-width catchlights and seeded accents into one GL_LINES submission.
   // Distinct line segments retain original coordinates, color and depth state.
   glBegin(GL_LINES);
   glColor3f(shade*.87f,shade*.72f,shade*.51f);  if(etchWest){vertex(x-.009,.08,y+.135);vertex(x-.009,.92,y+.135);} if(etchEast){vertex(x+1.009,.08,y+.135);vertex(x+1.009,.92,y+.135);} if(etchNorth){vertex(x+.135,.08,y-.009);vertex(x+.135,.92,y-.009);} if(etchSouth){vertex(x+.135,.08,y+1.009);vertex(x+.135,.92,y+1.009);}
   {const float warm=((x*17+y*31+combat.profile.palette*7)&3)==0?1.0f:.58f;glColor3f(shade*.80f*warm,shade*.51f*warm,shade*.30f*warm); if(etchWest){vertex(x-.014,.37,y+.23);vertex(x-.014,.63,y+.23);}if(etchEast){vertex(x+1.014,.37,y+.77);vertex(x+1.014,.63,y+.77);}if(etchNorth){vertex(x+.23,.37,y-.014);vertex(x+.23,.63,y-.014);}if(etchSouth){vertex(x+.77,.37,y+1.014);vertex(x+.77,.63,y+1.014);} }
   glEnd();
   } // end distance-gated exposed-face wall etching
   if(gArchitectureDiagnosticMode==1){
    glDisable(GL_TEXTURE_2D);glDisable(GL_FOG);
    glDisable(GL_DEPTH_TEST);glPolygonMode(GL_FRONT_AND_BACK,GL_LINE);
   }
   // v2.464: Separate essential, silhouette-defining wall structures from
   // distant micro-detail. The opaque wall and its normal depth backing are
   // always emitted above; close-range Gothic composition remains complete.
   // Diagnostics deliberately bypass the LOD to preserve F8/F9 comparisons.
   const bool fullWallDetail=ornamentVisible(CathedralOrnament::WallRelief);
   // v2.480: These three facade functions emit geometry only on exposed
   // wall faces. For a fully enclosed solid tile, bypass their per-face
   // hashing, material binds and empty GL-state changes entirely.
   // Keep power bays and superstructures unconditional: their structural
   // eligibility rules are independent of exposed wall faces.
   // v2.489: The three decorative facade generators previously ran for
   // every exposed wall in the world visibility radius, even though their
   // small-scale relief is imperceptible at that range. Restrict only these
   // secondary facades to a generous 32-tile detail horizon. Structural
   // power bays, superstructures, opaque walls and collision remain below.
   // Diagnostic modes deliberately retain every facade for comparison.
   const bool secondaryFacadeVisible=wallHasExposedFace &&
     ornamentVisible(CathedralOrnament::SecondaryFacade);
   if(secondaryFacadeVisible){
    drawArchitecture(w,x,y,combat.profile.palette,shade*sectorLight);
    drawComposedWall(w,x,y,combat.profile.palette,shade*sectorLight);
    drawRenaissanceFacade(w,x,y,combat.profile.palette,shade*sectorLight);
   }
   drawCathedralPowerBays(w,x,y,combat.profile.palette,shade*sectorLight);
   drawArchitecturalSuperstructure(w,x,y,combat.profile.palette,shade*sectorLight);
   // The expensive relief/props/light-rib passes add small ornaments rather
   // than the structural wall. Preserve them in the player's near field.
   if(fullWallDetail && wallHasExposedFace){
    drawMonumentalRelief(w,x,y,combat.profile.palette,shade*sectorLight);
    drawExteriorFacade(w,x,y,shade*sectorLight);
    drawFunctionalInteriors(w,x,y,combat.profile.palette,shade*sectorLight);
    drawAmbientProp(w,x,y,combat.profile.palette,sectorLight,frameTicks);
    drawMonumentalLightRibs(w,x,y,combat.profile.palette,sectorLight,frameTicks);
   }
   if(gArchitectureDiagnosticMode==1){
    glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
    glEnable(GL_DEPTH_TEST);glEnable(GL_FOG);
   }
  }else{
   const int zone=spatialZone(w,x,y);
   const int material=architecturalMaterial(w,x,y,combat.profile.palette);
   const auto atmosphere=sectorAtmosphere(x,y,combat.profile.palette);
   const auto pointLight=ProceduralLighting::sample(float(x)+.5f,float(y)+.5f,unsigned(combat.profile.palette));
   const float sectorLight = atmosphere.intensity + lampPool(x,y);
   const float tileVariation = float((x * 7 + y * 13) % 5) * .008f;
   glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,materialTextures[material*3+1]);
   // v2.494: distanceSquared is the exact same tile-center distance used by the
   // wall and visibility passes. Avoid recomputing hypot for every floor.
   const float proximity=std::exp(-float(std::sqrt(distanceSquared))*.16f);
   const float floorLight=(combat.profile.lighting=="dim"?.63f:combat.profile.lighting=="bright"?1.0f:.83f);
   glColor3f((floorLight+.20f*proximity)*sectorLight*pointLight.r*atmosphere.r+tileVariation,(floorLight+.20f*proximity)*sectorLight*pointLight.g*atmosphere.g+tileVariation,(floorLight+.20f*proximity)*sectorLight*pointLight.b*atmosphere.b+tileVariation);
   // Tessellate the heightfield in the direction of the ramp. Stair treads
   // are horizontal and the risers are vertical: never interpolate across a step.
   const char elevationTile=w.rows[y][x];
   const bool stepsTile=elevationTile=='s'||elevationTile=='S';
   const int segments=stepsTile?3:1;
   // v2.460: batch all floor treads and risers of this tile into one
   // textured quad submission; per-face colors remain unchanged.
   glBegin(GL_QUADS);
   for(int i=0;i<segments;++i){
    const double xa=x+double(i)/segments,xb=x+double(i+1)/segments;
    const double sample=stepsTile?xa+0.00001:xa;
    const double za=w.floorHeight(sample,y+.5);
    const double zb=stepsTile?za:w.floorHeight(xb-.00001,y+.5);
    texturedVertex(xa,za,y,double(i)/segments,0);texturedVertex(xb,zb,y,double(i+1)/segments,0);
    texturedVertex(xb,zb,y+1,double(i+1)/segments,1);texturedVertex(xa,za,y+1,double(i)/segments,1);
    if(stepsTile && i<segments-1){
     const double next=w.floorHeight(xb+.00001,y+.5);
     if(std::abs(next-zb)>.0001){
      glColor3f(.43f*sectorLight,.43f*sectorLight,.45f*sectorLight);
      vertex(xb,zb,y);vertex(xb,next,y);vertex(xb,next,y+1);vertex(xb,zb,y+1);
      glColor3f((floorLight+.20f*proximity)*sectorLight*pointLight.r*atmosphere.r+tileVariation,(floorLight+.20f*proximity)*sectorLight*pointLight.g*atmosphere.g+tileVariation,(floorLight+.20f*proximity)*sectorLight*pointLight.b*atmosphere.b+tileVariation);
     }
    }
   }
   glEnd();
   if(outdoor(w,x,y)){
    glDisable(GL_TEXTURE_2D);
    glColor3f(.24f*sectorLight,.38f*sectorLight,.65f*sectorLight);
    glBegin(GL_QUADS);
    vertex(x,6,y);vertex(x,6,y+1);vertex(x+1,6,y+1);vertex(x+1,6,y);
    glEnd();glEnable(GL_TEXTURE_2D);
   }
   // v1.75: a chamber roof replaces the ordinary tile ceiling.
   // Do not draw the flat ceiling over Gothic architectural roof details.
   const int roofOwner=resolvedRoof[static_cast<size_t>(y)*roofWidth+x];
   if(roofOwner==0 && !outdoor(w,x,y)){glBindTexture(GL_TEXTURE_2D,materialTextures[material*3+2]);glBegin(GL_TRIANGLES);glColor3f((.49f*sectorLight+.13f*proximity)*pointLight.r*atmosphere.r,(.49f*sectorLight+.13f*proximity)*pointLight.g*atmosphere.g,(.49f*sectorLight+.13f*proximity)*pointLight.b*atmosphere.b);
   emitContinuousCeilingTile(w,x,y);glEnd();}
   // v2.59.0: Continuous, textured roof underlay is deliberately placed ABOVE
   // the visible cathedral/arcade/vault soffit. It fills missing coverage at
   // ownership boundaries without adding freestanding wall-like seam slabs.
   // The roof itself is still drawn below this underlay, so its visible detail
   // remains intact; the underlay never enters the traversable door volume.
   if(roofOwner>0 && !outdoor(w,x,y)){
    glBindTexture(GL_TEXTURE_2D,materialTextures[material*3+2]);
    const float roofUnderlayShade=.92f+.08f*float(fixtureHash(x,y,combat.profile.palette)&3u)/3.0f;
    drawOwnedRoofBackingTile(w,x,y,sectorLight,roofUnderlayShade);
   }
   // v2.59.42: use the renderer-scope UV-mapped architecturalTexturedBox,
   // not the chamber-local stoneBox lambda (MSVC C3861).
   // v2.59.46: out-of-map neighbors are not corridor ceilings; avoid detached edge bands.
   // v2.59.39: continuous cathedral-to-corridor ceiling edge molding.
   // Only the roofed side owns this shallow overhead transition. It is
   // v2.462: Determine the four roof edges before opening their GL batch.
   // v2.459: Resolve corridor-facing roof edges once per visible roof tile.
   // These are identical to the old corridorEdge/corridorAt/unroofed predicates.
   const bool roofEdgeEligible=roofOwner>0 && !outdoor(w,x,y);
   auto isRoofCorridor=[&](int tx,int ty)->bool{
    return tx>=0 && ty>=0 && tx<roofWidth && ty<roofHeight
      && resolvedRoof[static_cast<size_t>(ty)*roofWidth+tx]==0 && !outdoor(w,tx,ty);
   };
   const bool roofEdgeW=roofEdgeEligible && isRoofCorridor(x-1,y);
   const bool roofEdgeE=roofEdgeEligible && isRoofCorridor(x+1,y);
   const bool roofEdgeN=roofEdgeEligible && isRoofCorridor(x,y-1);
   const bool roofEdgeS=roofEdgeEligible && isRoofCorridor(x,y+1);
   // v2.477: The roof-edge batch predicate already guarantees ownership,
   // indoor placement and at least one corridor-facing edge. Reuse the four
   // precomputed edge flags in the fascia rather than re-querying the world
   // for each decorative course. This preserves all emitted vertices/colors.
   // v2.461: Batch roof-edge masonry only when at least one seam exists.
   // v2.461: One textured GL_QUADS batch for the complete roof-edge masonry.
   // 200 potential cuboid emission sites previously opened separate batches;
   // all 43 texture bindings were identical, so bind once outside glBegin.
   // Per-layer glColor3f remains legal inside glBegin and preserves shading.
   // v2.463: Preserve all near-field Gothic fascia, but omit its 200
   // micro-cuboid emission sites beyond 20 tiles. The full structural roof,
   // vaulted ceiling, wall backing, collision and doorway remain unchanged.
   // The squared distance is already available in the world draw loop.
   const bool roofEdgeBatch=(roofEdgeW||roofEdgeE||roofEdgeN||roofEdgeS)
     && ornamentVisible(CathedralOrnament::RoofFascia);
   if(roofEdgeBatch){
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D,materialTextures[material*3+2]);
    glBegin(GL_QUADS);
   // entirely above the playable doorway clearance and is never a wall slab.
   {
    
    glColor3f(.43f*sectorLight,.46f*sectorLight,.52f*sectorLight);
    // v2.59.55: trim each edge against its perpendicular neighbor so the
    // first stone course never stacks two cuboids at cathedral corners.
    const bool west=roofEdgeW, east=roofEdgeE;
    const bool north=roofEdgeN, south=roofEdgeS;
    const double trimY0=north?y+.055:double(y), trimY1=south?y+.945:double(y+1);
    if(west && trimY1>trimY0)emitArchitecturalTexturedBox(x,.974,trimY0,x+.055,.994,trimY1);
    if(east && trimY1>trimY0)emitArchitecturalTexturedBox(x+.945,.974,trimY0,x+1,.994,trimY1);
    if(north)emitArchitecturalTexturedBox(x,.974,y,x+1,.994,y+.055);
    if(south)emitArchitecturalTexturedBox(x,.974,y+.945,x+1,.994,y+1);
   }
   // v2.59.63: inset mortar scoring across the first roof-edge course.
   // Texture and depth are confined to the ceiling join, never a door aperture.
   {
    
    glColor3f(.22f*sectorLight,.24f*sectorLight,.28f*sectorLight);
    if(roofEdgeW)emitArchitecturalTexturedBox(x+.022,.975,y+.24,x+.028,.979,y+.76);
    if(roofEdgeE)emitArchitecturalTexturedBox(x+.972,.975,y+.24,x+.978,.979,y+.76);
    if(roofEdgeN)emitArchitecturalTexturedBox(x+.24,.975,y+.022,x+.76,.979,y+.028);
    if(roofEdgeS)emitArchitecturalTexturedBox(x+.24,.975,y+.972,x+.76,.979,y+.978);
   }
   // v2.59.40: double stepped transition molding. A narrow upper
   // course reinforces the roof/corridor join without crossing doorways.
   {
    
    glColor3f(.31f*sectorLight,.35f*sectorLight,.40f*sectorLight);
    // v2.59.56: the upper stepped course uses the same single-owner
    // corner strategy, avoiding excess geometry and Z-fighting at joins.
    const bool west=roofEdgeW, east=roofEdgeE;
    const bool north=roofEdgeN, south=roofEdgeS;
    const double trimY0=north?y+.09:double(y), trimY1=south?y+.91:double(y+1);
    if(west && trimY1>trimY0)emitArchitecturalTexturedBox(x,.995,trimY0,x+.09,1.008,trimY1);
    if(east && trimY1>trimY0)emitArchitecturalTexturedBox(x+.91,.995,trimY0,x+1,1.008,trimY1);
    if(north)emitArchitecturalTexturedBox(x,.995,y,x+1,1.008,y+.09);
    if(south)emitArchitecturalTexturedBox(x,.995,y+.91,x+1,1.008,y+1);
   }
   // v2.59.64: secondary masonry scoring above the stepped ceiling course.
   {
    
    glColor3f(.39f*sectorLight,.39f*sectorLight,.43f*sectorLight);
    if(roofEdgeW)emitArchitecturalTexturedBox(x+.043,1.002,y+.31,x+.050,1.006,y+.69);
    if(roofEdgeE)emitArchitecturalTexturedBox(x+.950,1.002,y+.31,x+.957,1.006,y+.69);
    if(roofEdgeN)emitArchitecturalTexturedBox(x+.31,1.002,y+.043,x+.69,1.006,y+.050);
    if(roofEdgeS)emitArchitecturalTexturedBox(x+.31,1.002,y+.950,x+.69,1.006,y+.957);
   }
   // v2.59.47: recessed shadow joint at the vaulted/corridor interface.
   // The band is narrow, textured, and above head clearance; it cannot fill a doorway.
   {
    
    glColor3f(.22f*sectorLight,.25f*sectorLight,.30f*sectorLight);
    // v2.59.54: mitred corner clearance prevents double-thickness shadow
    // intersections where two perpendicular corridor edges meet.
    const double inset=.071;
    const double xStart=roofEdgeW?x+inset:double(x);
    const double xEnd=roofEdgeE?x+1-inset:double(x+1);
    const double yStart=roofEdgeN?y+inset:double(y);
    const double yEnd=roofEdgeS?y+1-inset:double(y+1);
    if(roofEdgeW)emitArchitecturalTexturedBox(x+.055,.989,yStart,x+.071,.994,yEnd);
    if(roofEdgeE)emitArchitecturalTexturedBox(x+.929,.989,yStart,x+.945,.994,yEnd);
    if(roofEdgeN)emitArchitecturalTexturedBox(xStart,.989,y+.055,xEnd,.994,y+.071);
    if(roofEdgeS)emitArchitecturalTexturedBox(xStart,.989,y+.929,xEnd,.994,y+.945);
   }
   // v2.59.57: thin inset accent follows only actual roof/corridor edges.
   // Its short segments are entirely above the door volume; it is a small
   // textured reveal rather than a wall, doorframe or new ceiling owner.
   {
    const bool west=roofEdgeW, east=roofEdgeE;
    const bool north=roofEdgeN, south=roofEdgeS;
    const double y0=north?y+.09:double(y), y1=south?y+.91:double(y+1);
    
    const float accentVariation=(fixtureHash(x,y,combat.profile.palette)&1u)?1.0f:.77f;
    glColor3f(.52f*sectorLight*accentVariation,.49f*sectorLight*accentVariation,.43f*sectorLight*accentVariation);
    if(west && y1>y0)emitArchitecturalTexturedBox(x+.09,.981,y0,x+.102,.986,y1);
    if(east && y1>y0)emitArchitecturalTexturedBox(x+.898,.981,y0,x+.91,.986,y1);
    if(north)emitArchitecturalTexturedBox(x+.09,.981,y+.09,x+.91,.986,y+.102);
    if(south)emitArchitecturalTexturedBox(x+.09,.981,y+.898,x+.91,.986,y+.91);
   }
   // v2.59.67: short center highlight on authentic roof/corridor interfaces.
   // Keep this small and overhead, not a fake wall, light source or collision solid.
   {
    const float shimmer=(fixtureHash(x,y,combat.profile.palette)&3u)==0u?.68f:.45f;
    
    glColor3f(.60f*sectorLight*shimmer,.55f*sectorLight*shimmer,.44f*sectorLight*shimmer);
    if(roofEdgeW)emitArchitecturalTexturedBox(x+.073,.982,y+.39,x+.078,.985,y+.61);
    if(roofEdgeE)emitArchitecturalTexturedBox(x+.922,.982,y+.39,x+.927,.985,y+.61);
    if(roofEdgeN)emitArchitecturalTexturedBox(x+.39,.982,y+.073,x+.61,.985,y+.078);
    if(roofEdgeS)emitArchitecturalTexturedBox(x+.39,.982,y+.922,x+.61,.985,y+.927);
   }
   // v2.59.0: The old narrow, untextured seam boxes were disconnected from
   // v2.59.68: Boundary stone brackets. Textured ceiling-edge detail only; never enters a doorway.
   {
    const bool edgeW=roofEdgeW,edgeE=roofEdgeE,edgeN=roofEdgeN,edgeS=roofEdgeS;
    
    glColor3f(.36f*sectorLight,.39f*sectorLight,.44f*sectorLight);
    if(edgeW)emitArchitecturalTexturedBox(x+.112,.956,y+.28,x+.14,.974,y+.38);
    if(edgeE)emitArchitecturalTexturedBox(x+.86,.956,y+.28,x+.888,.974,y+.38);
    if(edgeN)emitArchitecturalTexturedBox(x+.28,.956,y+.112,x+.38,.974,y+.14);
    if(edgeS)emitArchitecturalTexturedBox(x+.28,.956,y+.86,x+.38,.974,y+.888);
   }
   // v2.59.69: Opposite bracket pair. Textured ceiling-edge detail only; never enters a doorway.
   {
    const bool edgeW=roofEdgeW,edgeE=roofEdgeE,edgeN=roofEdgeN,edgeS=roofEdgeS;
    
    glColor3f(.38f*sectorLight,.40f*sectorLight,.46f*sectorLight);
    if(edgeW)emitArchitecturalTexturedBox(x+.112,.956,y+.62,x+.14,.974,y+.72);
    if(edgeE)emitArchitecturalTexturedBox(x+.86,.956,y+.62,x+.888,.974,y+.72);
    if(edgeN)emitArchitecturalTexturedBox(x+.62,.956,y+.112,x+.72,.974,y+.14);
    if(edgeS)emitArchitecturalTexturedBox(x+.62,.956,y+.86,x+.72,.974,y+.888);
   }
   // v2.59.70: Recessed central lintel plate. Textured ceiling-edge detail only; never enters a doorway.
   {
    const bool edgeW=roofEdgeW,edgeE=roofEdgeE,edgeN=roofEdgeN,edgeS=roofEdgeS;
    
    glColor3f(.30f*sectorLight,.34f*sectorLight,.40f*sectorLight);
    if(edgeW)emitArchitecturalTexturedBox(x+.102,.959,y+.42,x+.136,.970,y+.58);
    if(edgeE)emitArchitecturalTexturedBox(x+.864,.959,y+.42,x+.898,.970,y+.58);
    if(edgeN)emitArchitecturalTexturedBox(x+.42,.959,y+.102,x+.58,.970,y+.136);
    if(edgeS)emitArchitecturalTexturedBox(x+.42,.959,y+.864,x+.58,.970,y+.898);
   }
   // v2.59.71: Central plate glint. Textured ceiling-edge detail only; never enters a doorway.
   {
    const bool edgeW=roofEdgeW,edgeE=roofEdgeE,edgeN=roofEdgeN,edgeS=roofEdgeS;
    
    glColor3f(.56f*sectorLight,.49f*sectorLight,.38f*sectorLight);
    if(edgeW)emitArchitecturalTexturedBox(x+.114,.958,y+.47,x+.124,.962,y+.53);
    if(edgeE)emitArchitecturalTexturedBox(x+.876,.958,y+.47,x+.886,.962,y+.53);
    if(edgeN)emitArchitecturalTexturedBox(x+.47,.958,y+.114,x+.53,.962,y+.124);
    if(edgeS)emitArchitecturalTexturedBox(x+.47,.958,y+.876,x+.53,.962,y+.886);
   }
   // v2.59.72: Ceiling edge masonry scoring. Textured ceiling-edge detail only; never enters a doorway.
   {
    const bool edgeW=roofEdgeW,edgeE=roofEdgeE,edgeN=roofEdgeN,edgeS=roofEdgeS;
    
    glColor3f(.24f*sectorLight,.27f*sectorLight,.32f*sectorLight);
    if(edgeW)emitArchitecturalTexturedBox(x+.145,.959,y+.15,x+.150,.968,y+.23);
    if(edgeE)emitArchitecturalTexturedBox(x+.850,.959,y+.15,x+.855,.968,y+.23);
    if(edgeN)emitArchitecturalTexturedBox(x+.15,.959,y+.145,x+.23,.968,y+.150);
    if(edgeS)emitArchitecturalTexturedBox(x+.15,.959,y+.850,x+.23,.968,y+.855);
   }
   // v2.59.73: Second edge masonry scoring. Textured ceiling-edge detail only; never enters a doorway.
   {
    const bool edgeW=roofEdgeW,edgeE=roofEdgeE,edgeN=roofEdgeN,edgeS=roofEdgeS;
    
    glColor3f(.24f*sectorLight,.27f*sectorLight,.32f*sectorLight);
    if(edgeW)emitArchitecturalTexturedBox(x+.145,.959,y+.77,x+.150,.968,y+.85);
    if(edgeE)emitArchitecturalTexturedBox(x+.850,.959,y+.77,x+.855,.968,y+.85);
    if(edgeN)emitArchitecturalTexturedBox(x+.77,.959,y+.145,x+.85,.968,y+.150);
    if(edgeS)emitArchitecturalTexturedBox(x+.77,.959,y+.850,x+.85,.968,y+.855);
   }
   // v2.59.74: Warm stone bevel. Textured ceiling-edge detail only; never enters a doorway.
   {
    const bool edgeW=roofEdgeW,edgeE=roofEdgeE,edgeN=roofEdgeN,edgeS=roofEdgeS;
    
    glColor3f(.48f*sectorLight,.43f*sectorLight,.39f*sectorLight);
    if(edgeW)emitArchitecturalTexturedBox(x+.151,.967,y+.25,x+.158,.974,y+.75);
    if(edgeE)emitArchitecturalTexturedBox(x+.842,.967,y+.25,x+.849,.974,y+.75);
    if(edgeN)emitArchitecturalTexturedBox(x+.25,.967,y+.151,x+.75,.974,y+.158);
    if(edgeS)emitArchitecturalTexturedBox(x+.25,.967,y+.842,x+.75,.974,y+.849);
   }
   // v2.59.75: Cool stone shadow bevel. Textured ceiling-edge detail only; never enters a doorway.
   {
    const bool edgeW=roofEdgeW,edgeE=roofEdgeE,edgeN=roofEdgeN,edgeS=roofEdgeS;
    
    glColor3f(.20f*sectorLight,.25f*sectorLight,.31f*sectorLight);
    if(edgeW)emitArchitecturalTexturedBox(x+.160,.969,y+.26,x+.166,.975,y+.74);
    if(edgeE)emitArchitecturalTexturedBox(x+.834,.969,y+.26,x+.840,.975,y+.74);
    if(edgeN)emitArchitecturalTexturedBox(x+.26,.969,y+.160,x+.74,.975,y+.166);
    if(edgeS)emitArchitecturalTexturedBox(x+.26,.969,y+.834,x+.74,.975,y+.840);
   }
   // v2.59.76: Seeded mineral inlay. Textured ceiling-edge detail only; never enters a doorway.
   {
    const bool edgeW=roofEdgeW,edgeE=roofEdgeE,edgeN=roofEdgeN,edgeS=roofEdgeS;
    
    glColor3f(.44f*sectorLight,.52f*sectorLight,.58f*sectorLight);
    if(edgeW)emitArchitecturalTexturedBox(x+.121,.953,y+.455,x+.129,.958,y+.485);
    if(edgeE)emitArchitecturalTexturedBox(x+.871,.953,y+.455,x+.879,.958,y+.485);
    if(edgeN)emitArchitecturalTexturedBox(x+.455,.953,y+.121,x+.485,.958,y+.129);
    if(edgeS)emitArchitecturalTexturedBox(x+.455,.953,y+.871,x+.485,.958,y+.879);
   }
   // v2.59.77: Secondary mineral inlay. Textured ceiling-edge detail only; never enters a doorway.
   {
    const bool edgeW=roofEdgeW,edgeE=roofEdgeE,edgeN=roofEdgeN,edgeS=roofEdgeS;
    
    glColor3f(.45f*sectorLight,.36f*sectorLight,.28f*sectorLight);
    if(edgeW)emitArchitecturalTexturedBox(x+.121,.953,y+.515,x+.129,.958,y+.545);
    if(edgeE)emitArchitecturalTexturedBox(x+.871,.953,y+.515,x+.879,.958,y+.545);
    if(edgeN)emitArchitecturalTexturedBox(x+.515,.953,y+.121,x+.545,.958,y+.129);
    if(edgeS)emitArchitecturalTexturedBox(x+.515,.953,y+.871,x+.545,.958,y+.879);
   }
   // v2.59.110+: broad, textured cathedral transition stonework.
   // Only roof-owned tiles next to genuine interior corridor tiles participate.
   // All masonry remains at or above .92, outside the door opening.
   {
    auto edgeCorridor=[&](int tx,int ty)->bool{
     return tx>=0 && ty>=0 && tx<roofWidth && ty<roofHeight
       && resolvedRoof[static_cast<size_t>(ty)*roofWidth+tx]==0 && !outdoor(w,tx,ty);
    };
    const bool bw=edgeCorridor(x-1,y),be=edgeCorridor(x+1,y),bn=edgeCorridor(x,y-1),bs=edgeCorridor(x,y+1);
    
    glColor3f(.17f*sectorLight,.19f*sectorLight,.25f*sectorLight);
    if(bw)emitArchitecturalTexturedBox(x+.058,.936,y+.18,x+.095,.965,y+.82);
    if(be)emitArchitecturalTexturedBox(x+.905,.936,y+.18,x+.942,.965,y+.82);
    if(bn)emitArchitecturalTexturedBox(x+.18,.936,y+.058,x+.82,.965,y+.095);
    if(bs)emitArchitecturalTexturedBox(x+.18,.936,y+.905,x+.82,.965,y+.942);
    // Broad elevated coping forms a recognizable silhouette at the roof seam.
    glColor3f(.35f*sectorLight,.33f*sectorLight,.36f*sectorLight);
    if(bw)emitArchitecturalTexturedBox(x+.064,.966,y+.20,x+.092,.985,y+.80);
    if(be)emitArchitecturalTexturedBox(x+.908,.966,y+.20,x+.936,.985,y+.80);
    if(bn)emitArchitecturalTexturedBox(x+.20,.966,y+.064,x+.80,.985,y+.092);
    if(bs)emitArchitecturalTexturedBox(x+.20,.966,y+.908,x+.80,.985,y+.936);
    // Warm upper bevel catches cathedral lighting without a flat white slab.
    glColor3f(.56f*sectorLight,.41f*sectorLight,.29f*sectorLight);
    if(bw)emitArchitecturalTexturedBox(x+.066,.986,y+.22,x+.090,.990,y+.78);
    if(be)emitArchitecturalTexturedBox(x+.910,.986,y+.22,x+.934,.990,y+.78);
    if(bn)emitArchitecturalTexturedBox(x+.22,.986,y+.066,x+.78,.990,y+.090);
    if(bs)emitArchitecturalTexturedBox(x+.22,.986,y+.910,x+.78,.990,y+.934);
    // Deep inset shadow reveal beneath the coping emphasizes thickness.
    glColor3f(.09f*sectorLight,.12f*sectorLight,.18f*sectorLight);
    if(bw)emitArchitecturalTexturedBox(x+.059,.929,y+.23,x+.065,.935,y+.77);
    if(be)emitArchitecturalTexturedBox(x+.935,.929,y+.23,x+.941,.935,y+.77);
    if(bn)emitArchitecturalTexturedBox(x+.23,.929,y+.059,x+.77,.935,y+.065);
    if(bs)emitArchitecturalTexturedBox(x+.23,.929,y+.935,x+.77,.9355,y+.941);
    // Paired structural stone feet create a stronger rhythm at corridor seams.
    glColor3f(.29f*sectorLight,.30f*sectorLight,.35f*sectorLight);
    if(bw)emitArchitecturalTexturedBox(x+.056,.916,y+.24,x+.101,.966,y+.33);
    if(be)emitArchitecturalTexturedBox(x+.899,.916,y+.24,x+.944,.966,y+.33);
    if(bn)emitArchitecturalTexturedBox(x+.24,.916,y+.056,x+.33,.966,y+.101);
    if(bs)emitArchitecturalTexturedBox(x+.24,.916,y+.899,x+.33,.966,y+.944);
    // Matching second foot balances the exposed wall-edge composition.
    glColor3f(.29f*sectorLight,.30f*sectorLight,.35f*sectorLight);
    if(bw)emitArchitecturalTexturedBox(x+.056,.916,y+.67,x+.101,.966,y+.76);
    if(be)emitArchitecturalTexturedBox(x+.899,.916,y+.67,x+.944,.966,y+.76);
    if(bn)emitArchitecturalTexturedBox(x+.67,.916,y+.056,x+.76,.966,y+.101);
    if(bs)emitArchitecturalTexturedBox(x+.67,.916,y+.899,x+.76,.966,y+.944);
    // Recessed central vertical stone key breaks up monotonous straight fascia.
    glColor3f(.13f*sectorLight,.16f*sectorLight,.21f*sectorLight);
    if(bw)emitArchitecturalTexturedBox(x+.060,.923,y+.46,x+.066,.965,y+.54);
    if(be)emitArchitecturalTexturedBox(x+.934,.923,y+.46,x+.940,.965,y+.54);
    if(bn)emitArchitecturalTexturedBox(x+.46,.923,y+.060,x+.54,.965,y+.066);
    if(bs)emitArchitecturalTexturedBox(x+.46,.923,y+.934,x+.54,.965,y+.940);
    // Low-saturation mineral inset contrasts the warm bevel at a readable scale.
    const float mineral= .78f + .08f*float(fixtureHash(x,y,combat.profile.palette)&3u);
    glColor3f(.18f*sectorLight*mineral,.33f*sectorLight*mineral,.40f*sectorLight*mineral);
    if(bw)emitArchitecturalTexturedBox(x+.067,.966,y+.38,x+.089,.971,y+.62);
    if(be)emitArchitecturalTexturedBox(x+.911,.966,y+.38,x+.933,.971,y+.62);
    if(bn)emitArchitecturalTexturedBox(x+.38,.966,y+.067,x+.62,.971,y+.089);
    if(bs)emitArchitecturalTexturedBox(x+.38,.966,y+.911,x+.62,.971,y+.933);
   }
   // v2.462: Reuse the four corridor-facing roof-edge flags for fascia.
   // Both systems use the same roof ownership and indoor predicates.
   const bool hasRoofSeam=roofEdgeEligible;
   const bool seamWest=roofEdgeW, seamEast=roofEdgeE;
   const bool seamNorth=roofEdgeN, seamSouth=roofEdgeS;
   // v2.59.118: Heavy cathedral wall crown. Recessed cathedral fascia; never bridges a portal.
   if(hasRoofSeam && ((x+y)%1==0)){
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.190f*sectorLight,0.220f*sectorLight,0.290f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.050,0.875,y+0.140,x+0.062,0.915,y+0.860);
    if(east)emitArchitecturalTexturedBox(x+0.938,0.875,y+0.140,x+0.950,0.915,y+0.860);
    if(north)emitArchitecturalTexturedBox(x+0.140,0.875,y+0.050,x+0.860,0.915,y+0.062);
    if(south)emitArchitecturalTexturedBox(x+0.140,0.875,y+0.938,x+0.860,0.915,y+0.950);
   }
   // v2.59.119: Deep wall crown relief. Recessed cathedral fascia; never bridges a portal.
   {
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.080f*sectorLight,0.110f*sectorLight,0.170f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.045,0.864,y+0.170,x+0.057,0.875,y+0.830);
    if(east)emitArchitecturalTexturedBox(x+0.943,0.864,y+0.170,x+0.955,0.875,y+0.830);
    if(north)emitArchitecturalTexturedBox(x+0.170,0.864,y+0.045,x+0.830,0.875,y+0.057);
    if(south)emitArchitecturalTexturedBox(x+0.170,0.864,y+0.943,x+0.830,0.875,y+0.955);
   }
   // v2.59.120: Upper cathedral stone shelf. Recessed cathedral fascia; never bridges a portal.
   {
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.370f*sectorLight,0.340f*sectorLight,0.320f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.065,0.913,y+0.180,x+0.077,0.932,y+0.820);
    if(east)emitArchitecturalTexturedBox(x+0.923,0.913,y+0.180,x+0.935,0.932,y+0.820);
    if(north)emitArchitecturalTexturedBox(x+0.180,0.913,y+0.065,x+0.820,0.932,y+0.077);
    if(south)emitArchitecturalTexturedBox(x+0.180,0.913,y+0.923,x+0.820,0.932,y+0.935);
   }
   // v2.59.121: Wide shelf rim lighting. Recessed cathedral fascia; never bridges a portal.
   {
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.620f*sectorLight,0.440f*sectorLight,0.280f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.060,0.930,y+0.200,x+0.072,0.935,y+0.800);
    if(east)emitArchitecturalTexturedBox(x+0.928,0.930,y+0.200,x+0.940,0.935,y+0.800);
    if(north)emitArchitecturalTexturedBox(x+0.200,0.930,y+0.060,x+0.800,0.935,y+0.072);
    if(south)emitArchitecturalTexturedBox(x+0.200,0.930,y+0.928,x+0.800,0.935,y+0.940);
   }
   // v2.59.122: Recessed blue stone shadow. Recessed cathedral fascia; never bridges a portal.
   {
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.090f*sectorLight,0.190f*sectorLight,0.290f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.062,0.876,y+0.210,x+0.074,0.887,y+0.790);
    if(east)emitArchitecturalTexturedBox(x+0.926,0.876,y+0.210,x+0.938,0.887,y+0.790);
    if(north)emitArchitecturalTexturedBox(x+0.210,0.876,y+0.062,x+0.790,0.887,y+0.074);
    if(south)emitArchitecturalTexturedBox(x+0.210,0.876,y+0.926,x+0.790,0.887,y+0.938);
   }
   // v2.59.123: Paired monumental brackets. Recessed cathedral fascia; never bridges a portal.
   {
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.320f*sectorLight,0.330f*sectorLight,0.390f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.072,0.814,y+0.150,x+0.084,0.879,y+0.290);
    if(east)emitArchitecturalTexturedBox(x+0.916,0.814,y+0.150,x+0.928,0.879,y+0.290);
    if(north)emitArchitecturalTexturedBox(x+0.150,0.814,y+0.072,x+0.290,0.879,y+0.084);
    if(south)emitArchitecturalTexturedBox(x+0.150,0.814,y+0.916,x+0.290,0.879,y+0.928);
   }
   // v2.59.124: Second bracket shoulder. Recessed cathedral fascia; never bridges a portal.
   {
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.320f*sectorLight,0.330f*sectorLight,0.390f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.072,0.814,y+0.710,x+0.084,0.879,y+0.850);
    if(east)emitArchitecturalTexturedBox(x+0.916,0.814,y+0.710,x+0.928,0.879,y+0.850);
    if(north)emitArchitecturalTexturedBox(x+0.710,0.814,y+0.072,x+0.850,0.879,y+0.084);
    if(south)emitArchitecturalTexturedBox(x+0.710,0.814,y+0.916,x+0.850,0.879,y+0.928);
   }
   // v2.59.125: Bracket undercut shadows. Recessed cathedral fascia; never bridges a portal.
   {
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.100f*sectorLight,0.130f*sectorLight,0.190f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.075,0.807,y+0.150,x+0.087,0.818,y+0.290);
    if(east)emitArchitecturalTexturedBox(x+0.913,0.807,y+0.150,x+0.925,0.818,y+0.290);
    if(north)emitArchitecturalTexturedBox(x+0.150,0.807,y+0.075,x+0.290,0.818,y+0.087);
    if(south)emitArchitecturalTexturedBox(x+0.150,0.807,y+0.913,x+0.290,0.818,y+0.925);
   }
   // v2.59.126: Opposite bracket undercuts. Recessed cathedral fascia; never bridges a portal.
   {
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.100f*sectorLight,0.130f*sectorLight,0.190f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.075,0.807,y+0.710,x+0.087,0.818,y+0.850);
    if(east)emitArchitecturalTexturedBox(x+0.913,0.807,y+0.710,x+0.925,0.818,y+0.850);
    if(north)emitArchitecturalTexturedBox(x+0.710,0.807,y+0.075,x+0.850,0.818,y+0.087);
    if(south)emitArchitecturalTexturedBox(x+0.710,0.807,y+0.913,x+0.850,0.818,y+0.925);
   }
   // v2.59.127: Pilaster neck relief. Recessed cathedral fascia; never bridges a portal.
   {
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.390f*sectorLight,0.350f*sectorLight,0.310f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.071,0.842,y+0.430,x+0.083,0.896,y+0.570);
    if(east)emitArchitecturalTexturedBox(x+0.917,0.842,y+0.430,x+0.929,0.896,y+0.570);
    if(north)emitArchitecturalTexturedBox(x+0.430,0.842,y+0.071,x+0.570,0.896,y+0.083);
    if(south)emitArchitecturalTexturedBox(x+0.430,0.842,y+0.917,x+0.570,0.896,y+0.929);
   }
   // v2.59.128: Pilaster center dark channel. Recessed cathedral fascia; never bridges a portal.
   {
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.120f*sectorLight,0.170f*sectorLight,0.230f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.074,0.842,y+0.485,x+0.086,0.889,y+0.515);
    if(east)emitArchitecturalTexturedBox(x+0.914,0.842,y+0.485,x+0.926,0.889,y+0.515);
    if(north)emitArchitecturalTexturedBox(x+0.485,0.842,y+0.074,x+0.515,0.889,y+0.086);
    if(south)emitArchitecturalTexturedBox(x+0.485,0.842,y+0.914,x+0.515,0.889,y+0.926);
   }
   // v2.59.129: Pilaster amber highlight. Recessed cathedral fascia; never bridges a portal.
   {
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.570f*sectorLight,0.360f*sectorLight,0.200f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.075,0.889,y+0.445,x+0.087,0.898,y+0.555);
    if(east)emitArchitecturalTexturedBox(x+0.913,0.889,y+0.445,x+0.925,0.898,y+0.555);
    if(north)emitArchitecturalTexturedBox(x+0.445,0.889,y+0.075,x+0.555,0.898,y+0.087);
    if(south)emitArchitecturalTexturedBox(x+0.445,0.889,y+0.913,x+0.555,0.898,y+0.925);
   }
   // v2.59.130: Gothic voussoir left. Recessed cathedral fascia; never bridges a portal.
   {
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.280f*sectorLight,0.310f*sectorLight,0.370f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.080,0.904,y+0.310,x+0.092,0.935,y+0.370);
    if(east)emitArchitecturalTexturedBox(x+0.908,0.904,y+0.310,x+0.920,0.935,y+0.370);
    if(north)emitArchitecturalTexturedBox(x+0.310,0.904,y+0.080,x+0.370,0.935,y+0.092);
    if(south)emitArchitecturalTexturedBox(x+0.310,0.904,y+0.908,x+0.370,0.935,y+0.920);
   }
   // v2.59.131: Gothic voussoir right. Recessed cathedral fascia; never bridges a portal.
   {
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.280f*sectorLight,0.310f*sectorLight,0.370f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.080,0.904,y+0.630,x+0.092,0.935,y+0.690);
    if(east)emitArchitecturalTexturedBox(x+0.908,0.904,y+0.630,x+0.920,0.935,y+0.690);
    if(north)emitArchitecturalTexturedBox(x+0.630,0.904,y+0.080,x+0.690,0.935,y+0.092);
    if(south)emitArchitecturalTexturedBox(x+0.630,0.904,y+0.908,x+0.690,0.935,y+0.920);
   }
   // v2.59.132: Voussoir shadow seam. Recessed cathedral fascia; never bridges a portal.
   {
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.080f*sectorLight,0.120f*sectorLight,0.180f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.083,0.903,y+0.310,x+0.095,0.908,y+0.370);
    if(east)emitArchitecturalTexturedBox(x+0.905,0.903,y+0.310,x+0.917,0.908,y+0.370);
    if(north)emitArchitecturalTexturedBox(x+0.310,0.903,y+0.083,x+0.370,0.908,y+0.095);
    if(south)emitArchitecturalTexturedBox(x+0.310,0.903,y+0.905,x+0.370,0.908,y+0.917);
   }
   // v2.59.133: Opposite voussoir shadow seam. Recessed cathedral fascia; never bridges a portal.
   {
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.080f*sectorLight,0.120f*sectorLight,0.180f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.083,0.903,y+0.630,x+0.095,0.908,y+0.690);
    if(east)emitArchitecturalTexturedBox(x+0.905,0.903,y+0.630,x+0.917,0.908,y+0.690);
    if(north)emitArchitecturalTexturedBox(x+0.630,0.903,y+0.083,x+0.690,0.908,y+0.095);
    if(south)emitArchitecturalTexturedBox(x+0.630,0.903,y+0.905,x+0.690,0.908,y+0.917);
   }
   // v2.59.134: Central mineral key. Recessed cathedral fascia; never bridges a portal.
   {
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.180f*sectorLight,0.430f*sectorLight,0.520f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.079,0.937,y+0.465,x+0.091,0.946,y+0.535);
    if(east)emitArchitecturalTexturedBox(x+0.909,0.937,y+0.465,x+0.921,0.946,y+0.535);
    if(north)emitArchitecturalTexturedBox(x+0.465,0.937,y+0.079,x+0.535,0.946,y+0.091);
    if(south)emitArchitecturalTexturedBox(x+0.465,0.937,y+0.909,x+0.535,0.946,y+0.921);
   }
   // v2.59.135: Key amber rim. Recessed cathedral fascia; never bridges a portal.
   {
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.630f*sectorLight,0.380f*sectorLight,0.190f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.078,0.945,y+0.468,x+0.090,0.950,y+0.532);
    if(east)emitArchitecturalTexturedBox(x+0.910,0.945,y+0.468,x+0.922,0.950,y+0.532);
    if(north)emitArchitecturalTexturedBox(x+0.468,0.945,y+0.078,x+0.532,0.950,y+0.090);
    if(south)emitArchitecturalTexturedBox(x+0.468,0.945,y+0.910,x+0.532,0.950,y+0.922);
   }
   // v2.59.136: Cathedral rhythmic corbels A. Recessed cathedral fascia; never bridges a portal.
   if(((x+y)%2==0)){
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.330f*sectorLight,0.310f*sectorLight,0.320f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.070,0.802,y+0.250,x+0.082,0.848,y+0.340);
    if(east)emitArchitecturalTexturedBox(x+0.918,0.802,y+0.250,x+0.930,0.848,y+0.340);
    if(north)emitArchitecturalTexturedBox(x+0.250,0.802,y+0.070,x+0.340,0.848,y+0.082);
    if(south)emitArchitecturalTexturedBox(x+0.250,0.802,y+0.918,x+0.340,0.848,y+0.930);
   }
   // v2.59.137: Cathedral rhythmic corbels B. Recessed cathedral fascia; never bridges a portal.
   if(((x+y)%2==0)){
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.330f*sectorLight,0.310f*sectorLight,0.320f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.070,0.802,y+0.660,x+0.082,0.848,y+0.750);
    if(east)emitArchitecturalTexturedBox(x+0.918,0.802,y+0.660,x+0.930,0.848,y+0.750);
    if(north)emitArchitecturalTexturedBox(x+0.660,0.802,y+0.070,x+0.750,0.848,y+0.082);
    if(south)emitArchitecturalTexturedBox(x+0.660,0.802,y+0.918,x+0.750,0.848,y+0.930);
   }
   // v2.59.138: Alternate cool corbel shadow. Recessed cathedral fascia; never bridges a portal.
   if(((x+y)%2==1)){
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.090f*sectorLight,0.150f*sectorLight,0.220f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.073,0.799,y+0.250,x+0.085,0.805,y+0.340);
    if(east)emitArchitecturalTexturedBox(x+0.915,0.799,y+0.250,x+0.927,0.805,y+0.340);
    if(north)emitArchitecturalTexturedBox(x+0.250,0.799,y+0.073,x+0.340,0.805,y+0.085);
    if(south)emitArchitecturalTexturedBox(x+0.250,0.799,y+0.915,x+0.340,0.805,y+0.927);
   }
   // v2.59.139: Alternate warm corbel shadow. Recessed cathedral fascia; never bridges a portal.
   if(((x+y)%2==1)){
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.240f*sectorLight,0.150f*sectorLight,0.100f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.073,0.799,y+0.660,x+0.085,0.805,y+0.750);
    if(east)emitArchitecturalTexturedBox(x+0.915,0.799,y+0.660,x+0.927,0.805,y+0.750);
    if(north)emitArchitecturalTexturedBox(x+0.660,0.799,y+0.073,x+0.750,0.805,y+0.085);
    if(south)emitArchitecturalTexturedBox(x+0.660,0.799,y+0.915,x+0.750,0.805,y+0.927);
   }
   // v2.59.140: Procedural iron-stone inlay. Recessed cathedral fascia; never bridges a portal.
   if(((x+y)%3==0)){
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.160f*sectorLight,0.280f*sectorLight,0.360f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.072,0.952,y+0.400,x+0.084,0.961,y+0.600);
    if(east)emitArchitecturalTexturedBox(x+0.916,0.952,y+0.400,x+0.928,0.961,y+0.600);
    if(north)emitArchitecturalTexturedBox(x+0.400,0.952,y+0.072,x+0.600,0.961,y+0.084);
    if(south)emitArchitecturalTexturedBox(x+0.400,0.952,y+0.916,x+0.600,0.961,y+0.928);
   }
   // v2.59.141: Procedural amber inlay. Recessed cathedral fascia; never bridges a portal.
   if(((x+y)%3==1)){
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.480f*sectorLight,0.250f*sectorLight,0.120f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.072,0.952,y+0.400,x+0.084,0.961,y+0.600);
    if(east)emitArchitecturalTexturedBox(x+0.916,0.952,y+0.400,x+0.928,0.961,y+0.600);
    if(north)emitArchitecturalTexturedBox(x+0.400,0.952,y+0.072,x+0.600,0.961,y+0.084);
    if(south)emitArchitecturalTexturedBox(x+0.400,0.952,y+0.916,x+0.600,0.961,y+0.928);
   }
   // v2.59.142: Final architectural keystone highlight. Recessed cathedral fascia; never bridges a portal.
   if(((x+y)%3==2)){
    const bool west=seamWest,east=seamEast;
    const bool north=seamNorth,south=seamSouth;
    
    
    glColor3f(0.640f*sectorLight,0.470f*sectorLight,0.290f*sectorLight);
    if(west)emitArchitecturalTexturedBox(x+0.074,0.961,y+0.475,x+0.086,0.969,y+0.525);
    if(east)emitArchitecturalTexturedBox(x+0.914,0.961,y+0.475,x+0.926,0.969,y+0.525);
    if(north)emitArchitecturalTexturedBox(x+0.475,0.961,y+0.074,x+0.525,0.969,y+0.086);
    if(south)emitArchitecturalTexturedBox(x+0.475,0.961,y+0.914,x+0.525,0.969,y+0.926);
   }
   glEnd(); // v2.463: end the distance-gated fascia batch
   } // roofEdgeBatch
   // actual roof geometry and could appear as floating pale strips. Removed:
   // the continuous textured underlay above now owns seam coverage.
   // v2.445: compute portal/ceiling eligibility only once per visible tile.
   // architectureSolids allocates and constructs a vector of collision
   // geometry; previously the same tile could call it three times.
   const bool localCeilingCandidate=roofOwner==0;
   const bool localCeilingClear=localCeilingCandidate &&
    (!mayHaveArchitectureSolids(w,x,y) || cachedArchitectureSolids(w,x,y).empty());
   // v1.54: one ceiling composition owns each roofed tile. The old
   // per-tile luminaire was emitted even inside 9x9/7x7/5x5 assemblies,
   // crossing chamber vaults and creating detached ceiling objects.
   // Keep tile fixtures only where no chamber roof owns the tile.
   if(localCeilingClear)
    drawProceduralLuminaire(w,x,y,unsigned(combat.profile.palette));
   // v1.27: suppress nested ceiling compositions inside larger chambers.
   // Draw only the owning chamber's coherent roof, once at its anchor.
   if(roofOwner==9){if(x%9==4 && y%9==4)drawMonumentalCathedral(w,x,y,combat.profile.palette,sectorLight);}
   else if(roofOwner==7){if(x%7==3 && y%7==3)drawMonumentalArcade(w,x,y,combat.profile.palette,sectorLight);}
   else if(roofOwner==5){if(x%5==2 && y%5==2)drawGrandRoofSpan(w,x,y,combat.profile.palette,sectorLight);}
   else if(localCeilingClear) {
    // v2.58.1: only unowned, non-portal tiles may emit local ceilings.
    // Large roof footprints must never also receive per-tile vaults.
    // v1.30: A local tile gets ONE ceiling treatment. The old path drew
    // composed coffer borders and pointed vault ribs in the same vertical
    // interval, creating z-fighting and fragmented, overlapping silhouettes.
    // Large 9x9 nave roofs are handled exclusively by roof ownership above.
    // Use a stable tile/palette hash so the choice survives repeated builds.
    const unsigned localStyle=fixtureHash(x,y,combat.profile.palette);
    if((localStyle&3u)!=0u)
     drawVaultedCeiling(w,x,y,combat.profile.palette,sectorLight);
    else
     drawComposedCeiling(w,x,y,combat.profile.palette,sectorLight);
   }
   // v1.57: remove unreachable gallery branch. eligibleRoofAnchor(9)
   // implies dominantRoofFootprint==9 at its anchor; therefore the
   // v1.56 requirement of zero dominant ownership over the SAME 9x9
   // footprint could never be satisfied. Retain the helper for possible
   // future independently designated gallery spaces, but don't scan
   // 81 tiles per frame for a condition that is logically impossible.
   // v2.445: both portal passes only apply to traversable interior tiles.
   // Solid walls, exterior tiles and special floor markers cannot own them.
   if(!outdoor(w,x,y) && !w.solid(x,y) && w.rows[y][x]=='.'){
    // v2.448: avoid invoking two heavyweight portal classifiers on
    // ordinary floor tiles. These are necessary (not sufficient) shoulder
    // configurations; the existing full classifiers remain authoritative.
    const bool singleCandidate=(w.solid(x-1,y)&&w.solid(x+1,y)) ||
                               (w.solid(x,y-1)&&w.solid(x,y+1));
    const bool wideCandidate=(w.solid(x-2,y)&&w.solid(x+2,y)) ||
                             (w.solid(x,y-2)&&w.solid(x,y+2));
    if(singleCandidate)drawDoorPortal(w,x,y);
    if(wideCandidate)drawWideRoomTransition(w,x,y);
   }
   // v0.9.74: close ALL exposed sides of elevated floor geometry, not
   // only north/south edges against solid tiles. Each boundary is a vertical
   // textured skirt to the lower neighboring floor, including stair sides.
   // Adjacent non-elevation tiles have ground at z=0; no black void remains.
   if(elevationTile=='r'||elevationTile=='R'||elevationTile=='s'||elevationTile=='S'||elevationTile=='C'){
    glBindTexture(GL_TEXTURE_2D,materialTextures[material*3]);
    glColor3f(.72f*sectorLight*atmosphere.r,.72f*sectorLight*atmosphere.g,.72f*sectorLight*atmosphere.b);
    // v2.471: all four skirts use the same texture and color; emit them
    // in one batch instead of opening a batch for every exposed side.
    glBegin(GL_QUADS);
    auto edge=[&](double ax,double ay,double bx,double by,double neighbor){
     constexpr int parts=12; // samples resolve each of the three stair treads
     for(int j=0;j<parts;++j){
      const double t0=double(j)/parts,t1=double(j+1)/parts;
      const double x0=ax+(bx-ax)*t0,y0=ay+(by-ay)*t0;
      const double x1=ax+(bx-ax)*t1,y1=ay+(by-ay)*t1;
      const double h0=w.floorHeight(std::clamp(x0,x+.00001,x+.99999),std::clamp(y0,y+.00001,y+.99999));
      const double h1=w.floorHeight(std::clamp(x1-.000001,x+.00001,x+.99999),std::clamp(y1-.000001,y+.00001,y+.99999));
      if(h0<=neighbor+.0001 && h1<=neighbor+.0001)continue;
      texturedVertex(x0,neighbor,y0,t0,0);texturedVertex(x1,neighbor,y1,t1,0);
      texturedVertex(x1,std::max(neighbor,h1),y1,t1,h1);texturedVertex(x0,std::max(neighbor,h0),y0,t0,h0);
     }
    };
    if(w.solid(x,y-1)||w.floorHeight(x+.5,y-.5)<.001)edge(x,y,x+1,y,0);
    if(w.solid(x,y+1)||w.floorHeight(x+.5,y+1.5)<.001)edge(x+1,y+1,x,y+1,0);
    if(w.solid(x-1,y)||w.floorHeight(x-.5,y+.5)<.001)edge(x,y+1,x,y,0);
    if(w.solid(x+1,y)||w.floorHeight(x+1.5,y+.5)<.001)edge(x+1,y,x+1,y+1,0);
    glEnd();
   }
   glDisable(GL_ALPHA_TEST);glDisable(GL_TEXTURE_2D);
   // v0.9.69: roofs terminate at exterior openings. A narrow edge trim
   // marks the boundary without spanning an open courtyard or blocking it.
   if(!outdoor(w,x,y)){
    const bool roofEdgeW=outdoor(w,x-1,y),roofEdgeE=outdoor(w,x+1,y);
    const bool roofEdgeN=outdoor(w,x,y-1),roofEdgeS=outdoor(w,x,y+1);
    if(roofEdgeW||roofEdgeE||roofEdgeN||roofEdgeS){
     glColor3f(.27f*sectorLight,.25f*sectorLight,.24f*sectorLight);
     glBegin(GL_QUADS);
    if(roofEdgeW)emitArchitecturalBox(x, .91, y, x+.085,1.035,y+1);
    if(roofEdgeE)emitArchitecturalBox(x+.915,.91,y,x+1,1.035,y+1);
    if(roofEdgeN)emitArchitecturalBox(x,.91,y,x+1,1.035,y+.085);
    if(roofEdgeS)emitArchitecturalBox(x,.91,y+.915,x+1,1.035,y+1);
     glEnd();
    }
   }
   // v0.59: broad, immediately visible overhead structural ribs and
   // contrasting illuminated ceiling bays. All geometry stays above the
   // walkable volume and is purely decorative (no collision changes).
   if(localCeilingClear && !outdoor(w,x,y) && w.rows[y][x]=='.'){
    glDisable(GL_TEXTURE_2D);
    glBegin(GL_QUADS); // v2.457: one batch per decorated interior ceiling
    glColor3f(.13f*sectorLight,.18f*sectorLight,.25f*sectorLight);
    emitArchitecturalBox(x+.04,.855,y+.04,x+.96,.94,y+.16);
    emitArchitecturalBox(x+.04,.855,y+.84,x+.96,.94,y+.96);
    emitArchitecturalBox(x+.04,.855,y+.16,x+.16,.94,y+.84);
    emitArchitecturalBox(x+.84,.855,y+.16,x+.96,.94,y+.84);
    const bool amber=((x+y+combat.profile.palette)&1)!=0;
    if(amber)glColor3f(1.0f*sectorLight,.29f*sectorLight,.06f*sectorLight);
    else glColor3f(.05f*sectorLight,.52f*sectorLight,1.0f*sectorLight);
    emitArchitecturalBox(x+.22,.846,y+.085,x+.78,.855,y+.12);
    emitArchitecturalBox(x+.22,.846,y+.88,x+.78,.855,y+.915);
    glColor3f(.19f*sectorLight,.23f*sectorLight,.32f*sectorLight);
    emitArchitecturalBox(x+.30,.84,y+.30,x+.70,.89,y+.70);
    // v0.60: large continuous transverse vault ribs and a high-contrast
    // inset central spine, applied throughout navigable interior cells.
    // Decorative only: no world collision or portal topology changes.
    glColor3f(.09f*sectorLight,.12f*sectorLight,.18f*sectorLight);
    emitArchitecturalBox(x+.40,.76,y+.04,x+.60,.855,y+.96);
    emitArchitecturalBox(x+.04,.76,y+.40,x+.96,.855,y+.60);
    glColor3f(.48f*sectorLight,.50f*sectorLight,.55f*sectorLight);
    emitArchitecturalBox(x+.455,.783,y+.10,x+.545,.79,y+.90);
    if(amber)glColor3f(.95f*sectorLight,.34f*sectorLight,.08f*sectorLight);
    else glColor3f(.04f*sectorLight,.76f*sectorLight,.98f*sectorLight);
    emitArchitecturalBox(x+.460,.752,y+.16,x+.540,.767,y+.84);
    glEnd();
   }
   // v0.9.65: no opaque freestanding props in walkable tiles.
   // Overhead cross-beams only at open cells; never affect world collision.
   if(!outdoor(w,x,y) && zone==3 && ((x*19+y*31+combat.profile.palette*7)%7)==0){
    glColor3f(.60f*sectorLight,.53f*sectorLight,.40f*sectorLight);
    architecturalBox(x+.08,.93,y+.43,x+.92,.99,y+.53);
   }
  }
 }
 } // v2.475: end conservative circular row traversal
 // Alpha-keyed four-frame pixel-art sprites, camera-facing with depth testing.
 for(const auto&e:combat.enemies){if(e.hp<=0&&e.deathTime>=.7)continue;
  const double enemyDx=e.x-p.x,enemyDy=e.y-p.y;
  if(enemyDx*enemyDx+enemyDy*enemyDy>visibleRadiusSquared)continue;
  double vx=p.x-e.x,vy=p.y-e.y,len=std::hypot(vx,vy);if(len<.001)continue;
  double rx=-vy/len*.27,ry=vx/len*.27;
  const double dying=e.hp<=0?std::clamp(e.deathTime/.7,0.0,1.0):0.0;
  const bool moving=e.moveRequested && e.hp>0;
  const double stride=moving?std::sin(e.phase*11.0):std::sin(e.phase*2.0)*.25;
  const double bob=.038*stride-dying*.55-(e.stagger>0?.055:0.0);

  const bool spectre=combat.profile.faction=="spectres";
  const bool mutant=combat.profile.faction=="mutants";
  const bool sentinel=combat.profile.faction=="sentinels";
  const double bodyWidth=mutant?1.32:spectre?.70:sentinel?1.15:1.0;
  rx*=bodyWidth;ry*=bodyWidth;
  // Charged enemy glow warns of a pending ranged projectile.
  if(e.hp>0 && e.windup>0){
   const float pulse=.65f+.35f*std::sin(float(frameTicks)*.025f);
   glColor3f(1.f*pulse,.24f*pulse,.07f);
   glBegin(GL_QUADS);
   vertex(e.x-rx*.35,.67+bob,e.y-ry*.35);
   vertex(e.x+rx*.35,.67+bob,e.y+ry*.35);
   vertex(e.x+rx*.35,.81+bob,e.y+ry*.35);
   vertex(e.x-rx*.35,.81+bob,e.y-ry*.35);
   glEnd();
  }
  // v0.9.49: Removed the opaque faction backplate. It was an untextured
  // full-height quad behind every enemy, producing the visible rectangular
  // billboard even when the sprite's background alpha was correctly keyed.
  // Keep faction identity in the generated sprite itself, not in a solid quad.
  if(spriteTextures[0]){
   // Four-frame procedural animation, with a distinct attack pose when firing.
   const int pose=e.hp<=0?3:(e.windup>0||e.rangedCooldown<0.22?2:moving?(std::sin(e.phase*11.0)>0?1:3):0);
   const float frame=float(pose)*.25f;
   glDisable(GL_BLEND);glDepthMask(GL_TRUE);glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,0.5f);glBindTexture(GL_TEXTURE_2D,spriteTextures[0]);
   glDisable(GL_CULL_FACE);
   glColor3f(e.hp<=0?.45f:1.f,e.hp<=0?.45f:(e.stagger>0?.32f:1.f),e.hp<=0?.45f:(e.stagger>0?.32f:1.f));
   glBegin(GL_QUADS);
   glTexCoord2f(frame,1);vertex(e.x-rx,.05+bob,e.y-ry);
   glTexCoord2f(frame+.25f,1);vertex(e.x+rx,.05+bob,e.y+ry);
   glTexCoord2f(frame+.25f,0);vertex(e.x+rx,.90+bob,e.y+ry);
   glTexCoord2f(frame,0);vertex(e.x-rx,.90+bob,e.y-ry);
   glEnd();glDisable(GL_ALPHA_TEST);glDisable(GL_TEXTURE_2D);
  }else{
   glColor3f(.8f,.2f,.3f);glBegin(GL_QUADS);
   vertex(e.x-rx,.05+bob,e.y-ry);vertex(e.x+rx,.05+bob,e.y+ry);
   vertex(e.x+rx,.90+bob,e.y+ry);vertex(e.x-rx,.90+bob,e.y-ry);glEnd();
  }
 }
 // Collectibles and enemy plasma shots: camera-facing 3D billboards.
 // Distinctive health kits replace the old neon-green placeholder rectangles.
 // Billboards retain the original pickup hitboxes and collection logic.
 for(const auto& item:combat.pickups){if(!item.active)continue;
  const double dx=p.x-item.x,dy=p.y-item.y,len=std::max(.001,std::hypot(dx,dy));
  const double rx=-dy/len*.17,ry=dx/len*.17;
  const double bob=.025*std::sin(double(frameTicks)*.004+item.x);
  // Layered pickup details were exactly coplanar, producing depth-buffer
  // z-fighting (visible flashing). Give each successive face a small,
  // deterministic camera-facing offset while retaining normal depth testing
  // against the environment. Enemy animation is intentionally unchanged.
  int pickupLayer=0;
  auto panel=[&](double left,double right,double low,double high,float red,float green,float blue){
   const double towardCamera=0.0015*double(++pickupLayer);
   const double px=dx/len*towardCamera,py=dy/len*towardCamera;
   glColor3f(red,green,blue);glBegin(GL_QUADS);
   vertex(item.x+px+rx*left,low+bob,item.y+py+ry*left);
   vertex(item.x+px+rx*right,low+bob,item.y+py+ry*right);
   vertex(item.x+px+rx*right,high+bob,item.y+py+ry*right);
   vertex(item.x+px+rx*left,high+bob,item.y+py+ry*left);glEnd();
  };
  if(item.health){
   panel(-1.10,1.10,.10,.42,.07f,.12f,.16f); // dark casing
   panel(-.33,.33,.40,.47,.19f,.25f,.29f); // carrying handle
   panel(-.89,.89,.14,.38,.76f,.80f,.75f); // medical enamel
   panel(-.18,.18,.17,.35,.84f,.14f,.18f); // red cross vertical
   panel(-.51,.51,.235,.285,.84f,.14f,.18f); // red cross horizontal
   panel(-.82,.82,.12,.155,.16f,.42f,.43f); // bottom metal trim
   panel(-.98,-.83,.22,.30,.28f,.34f,.39f); // left clasp
   panel(.83,.98,.22,.30,.28f,.34f,.39f); // right clasp
  }else if(item.precision){
   panel(-1,1,.12,.45,.20f,.11f,.28f);
   panel(-.7,.7,.19,.39,.76f,.28f,.90f);
   panel(-.12,.12,.15,.43,.94f,.74f,.99f);
   panel(-.84,.84,.13,.17,.35f,.25f,.48f);
  }else{
   panel(-1,1,.12,.44,.27f,.20f,.08f);
   panel(-.78,.78,.18,.39,.88f,.68f,.18f);
   panel(-.55,.55,.27,.31,.18f,.15f,.10f);
   panel(-.85,.85,.12,.16,.38f,.29f,.12f);
  }
 }
 for(const auto& b:combat.projectiles){
  const float pulse=.75f+.25f*std::sin(float(frameTicks)*.025f);
  glColor3f(.25f*pulse,.8f*pulse,1.f);const double r=.09+.035*pulse;
  // A short translucent-looking tail provides directional projectile feedback.
  glBegin(GL_QUADS);vertex(b.x-r,.42,b.y);vertex(b.x+r,.42,b.y);
  vertex(b.x+r,.60,b.y);vertex(b.x-r,.60,b.y);glEnd();
  glColor3f(.08f*pulse,.32f*pulse,.55f*pulse);
  glBegin(GL_QUADS);vertex(b.x-b.vx*.24-r*.5,.47,b.y-b.vy*.24);vertex(b.x-b.vx*.24+r*.5,.47,b.y-b.vy*.24);
  vertex(b.x+r*.5,.55,b.y);vertex(b.x-r*.5,.55,b.y);glEnd();
 }
 // Screen-space health bar, damage feedback, weapon view model, and hit reticle.
 glDisable(GL_FOG);
 glDisable(GL_DEPTH_TEST);glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();
 glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
 glBegin(GL_QUADS);
 // Legacy health bar removed; the overlay owns all health display.
 if(combat.damageFlash>0){
  glColor4f(.8f,.06f,.06f,1.f);
  const float b=.015f;
  glVertex2f(-1,-1);glVertex2f(1,-1);glVertex2f(1,-1+b);glVertex2f(-1,-1+b);
  glVertex2f(-1,1-b);glVertex2f(1,1-b);glVertex2f(1,1);glVertex2f(-1,1);
  glVertex2f(-1,-1);glVertex2f(-1+b,-1);glVertex2f(-1+b,1);glVertex2f(-1,1);
  glVertex2f(1-b,-1);glVertex2f(1,-1);glVertex2f(1,1);glVertex2f(1-b,1);
 }
 glEnd();
 // Weapon drawn in screen coordinates: no world-space depth occlusion.
 // Kickback animates after each shot; flash is intentionally short-lived.
 const float kick=float(combat.weaponKick)*.55f;
 const float sway=.012f*std::sin(float(frameTicks)*.003f);
 glPushMatrix();glTranslatef(sway,0.f,0.f);
 const float left=combat.weapon==1?-.22f:-.28f;
 const float right=combat.weapon==1?.22f:.28f;
 if(spriteTextures[1]){
  glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,0.5f);glBindTexture(GL_TEXTURE_2D,spriteTextures[1]);
  glColor3f(1,1,1);glBegin(GL_QUADS);
  const float frame=combat.weaponFlash>0?.5f:0.f;
  glTexCoord2f(frame,1);glVertex2f(left,-1.f-kick);
  glTexCoord2f(frame+.5f,1);glVertex2f(right,-1.f-kick);
  glTexCoord2f(frame+.5f,0);glVertex2f(right,-.52f-kick);
  glTexCoord2f(frame,0);glVertex2f(left,-.52f-kick);
  glEnd();glDisable(GL_ALPHA_TEST);glDisable(GL_TEXTURE_2D);
 }else{
  glBegin(GL_QUADS);glColor3f(.2f,.3f,.4f);
  glVertex2f(left,-1.f-kick);glVertex2f(right,-1.f-kick);
  glVertex2f(right*.7f,-.65f-kick);glVertex2f(left*.7f,-.65f-kick);glEnd();
 }
 glPopMatrix();
 // Muzzle flare, visible briefly after a shot.
 if(combat.weaponFlash>0){
  const float strength=float(std::clamp(combat.weaponFlash*10.0,0.0,1.0));
  glDisable(GL_TEXTURE_2D);glBegin(GL_TRIANGLES);glColor3f(1.f,.85f*strength,.23f*strength);
  glVertex2f(0,-.53f-kick);glVertex2f(-.075f*strength,-.67f-kick);glVertex2f(.075f*strength,-.67f-kick);glEnd();
 }
 // Legacy ammunition bar removed: the themed HUD has its own ammo meter.
 glColor3f(combat.hitFlash>0?1.f:.7f,combat.hitFlash>0?.24f:.9f,combat.hitFlash>0?.20f:.75f);
 glBegin(GL_LINES);
 if(combat.hitFlash>0){glVertex2f(-.028f,-.03f);glVertex2f(-.013f,-.014f);glVertex2f(.028f,.03f);glVertex2f(.013f,.014f);glVertex2f(-.028f,.03f);glVertex2f(-.013f,.014f);glVertex2f(.028f,-.03f);glVertex2f(.013f,-.014f);}
 glEnd();
 glColor3f(paused?.8f:.95f,paused?.3f:.95f,.75f);
 glBegin(GL_LINES);glVertex2f(-.018f,0);glVertex2f(-.005f,0);glVertex2f(.005f,0);glVertex2f(.018f,0);
 glVertex2f(0,-.026f);glVertex2f(0,-.008f);glVertex2f(0,.008f);glVertex2f(0,.026f);glEnd();
 // v0.9.34: original pixel-art HUD, composited over the entire 3D framebuffer.
 glDisable(GL_DEPTH_TEST);glDisable(GL_TEXTURE_2D);
 glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
 const int theme=((combat.profile.palette%6)+6)%6;
 const float accents[6][3]={{.25f,.85f,.93f},{.96f,.52f,.43f},{.48f,.94f,.64f},{.98f,.77f,.34f},{.51f,.70f,1.f},{.89f,.55f,.94f}};
 const float* ac=accents[theme];
 auto quad=[](float x,float y,float w,float h,float r,float g,float b,float alpha){
  glColor4f(r,g,b,alpha);glBegin(GL_QUADS);
  glVertex2f(x,y);glVertex2f(x+w,y);glVertex2f(x+w,y+h);glVertex2f(x,y+h);glEnd();
 };
 auto line=[](float x,float y,float xx,float yy,float r,float g,float b,float alpha){
  glColor4f(r,g,b,alpha);glBegin(GL_LINES);glVertex2f(x,y);glVertex2f(xx,yy);glEnd();
 };
 auto frame=[&](float x,float y,float w,float h,float alpha){
  quad(x,y,w,h,.025f,.037f,.058f,alpha);
  quad(x,y+h-.007f,w,.007f,ac[0],ac[1],ac[2],.83f);
  line(x,y,x+w,y,.33f,.43f,.53f,.72f);
  line(x,y,x,y+h,.33f,.43f,.53f,.72f);
  line(x+w,y,x+w,y+h,.33f,.43f,.53f,.72f);
 };
 // The 5x7 font is top-anchored and extends DOWN seven glyph pixels.
 // Fit by both width AND height, not just horizontal characters.
 auto fittedBox=[&](const std::string& t,float x,float top,float requested,float right,float bottom){
  if(t.empty()||right<=x||top<=bottom)return;
  const float byWidth=(right-x)/(6.f*float(t.size()));
  const float byHeight=(top-bottom)/7.f;
  const float actual=std::min({requested,byWidth,byHeight});
  if(actual<.002f)return;
  uiText(t,x,top,actual);
 };
 auto fitted=[&](const std::string& t,float x,float top,float size,float right){
  fittedBox(t,x,top,size,right,top-.065f);
 };
 auto meter=[&](float x,float y,float w,float fraction,float r,float g,float b){
  quad(x,y,w,.012f,.17f,.20f,.26f,.85f);
  quad(x,y,w*std::clamp(fraction,0.f,1.f),.012f,r,g,b,.98f);
 };
 auto weaponIcon=[&](int slot,float cx,float cy,float scale){
  // Original geometric weapon silhouettes, not borrowed sprites.
  glBegin(GL_QUADS);
  if(slot==1){
   glVertex2f(cx-scale,cy);glVertex2f(cx+scale,cy);glVertex2f(cx+scale,cy+scale*.30f);glVertex2f(cx-scale,cy+scale*.30f);
   glVertex2f(cx-scale*.25f,cy-scale*.55f);glVertex2f(cx+scale*.25f,cy-scale*.55f);glVertex2f(cx+scale*.25f,cy);glVertex2f(cx-scale*.25f,cy);
  }else if(slot==2){
   glVertex2f(cx-scale,cy);glVertex2f(cx+scale,cy);glVertex2f(cx+scale,cy+scale*.23f);glVertex2f(cx-scale,cy+scale*.23f);
   glVertex2f(cx-scale*.5f,cy-scale*.50f);glVertex2f(cx+scale*.18f,cy-scale*.50f);glVertex2f(cx+scale*.18f,cy);glVertex2f(cx-scale*.5f,cy);
  }else{
   glVertex2f(cx-scale,cy);glVertex2f(cx+scale,cy);glVertex2f(cx+scale,cy+scale*.17f);glVertex2f(cx-scale,cy+scale*.17f);
   glVertex2f(cx+scale*.38f,cy-scale*.40f);glVertex2f(cx+scale*.72f,cy-scale*.40f);glVertex2f(cx+scale*.72f,cy);glVertex2f(cx+scale*.38f,cy);
  }
  glEnd();
 };
 const std::string objective=combat.profile.objective;
 std::string goal,progress,brief;
 float fraction=0;
 if(objective=="recover"){
  goal="RECOVER INTELLIGENCE";progress=std::to_string(combat.intelCollected)+" / 3";
  fraction=float(combat.intelCollected)/3.f;
  brief="LOCATE THREE DATA CACHES IN THE COMPLEX.";
 }else if(objective=="survive"){
  goal="HOLD THE POSITION";progress=std::to_string((int)combat.elapsed)+" / "+std::to_string(combat.profile.surviveSeconds)+" SEC";
  fraction=float(combat.elapsed)/float(std::max(1,combat.profile.surviveSeconds));
  brief="STAY ALIVE UNTIL THE EXTRACTION WINDOW.";
 }else if(objective=="purge"){
  const int target=std::max(1,(int(combat.enemies.size())*3+3)/4);
  goal="CLEAR HOSTILE FORCES";progress=std::to_string(combat.kills)+" / "+std::to_string(target);
  fraction=float(combat.kills)/float(target);
  brief="NEUTRALIZE THE REQUIRED HOSTILE CONTINGENT.";
 }else{
  goal="ELIMINATE ALL HOSTILES";progress=std::to_string(combat.kills)+" / "+std::to_string(combat.enemies.size());
  fraction=float(combat.kills)/float(std::max(size_t(1),combat.enemies.size()));
  brief="SWEEP THE FACILITY AND REMOVE ALL THREATS.";
 }
 // Screen-space HUD regions: each line has a separate non-overlapping vertical band.
 // Top-left objective and top-right weapon stack do not share any rectangle.
 frame(-.97f,.825f,.60f,.15f,.64f);
 glColor3f(ac[0],ac[1],ac[2]);fittedBox(goal,-.945f,.950f,.010f,-.405f,.912f);
 glColor3f(.92f,.93f,.90f);fittedBox(progress,-.945f,.900f,.009f,-.405f,.864f);
 meter(-.945f,.843f,.54f,fraction,ac[0],ac[1],ac[2]);
 // Bottom capsules: label at top, number in middle, bar at bottom.
 frame(-.97f,-.965f,.34f,.19f,.68f);
 glColor3f(.53f,.97f,.64f);fittedBox("HEALTH",-.945f,-.797f,.008f,-.665f,-.835f);
 glColor3f(.96f,.97f,.93f);fittedBox(std::to_string(combat.playerHealth),-.945f,-.847f,.012f,-.665f,-.931f);
 meter(-.94f,-.950f,.275f,float(combat.playerHealth)/100.f,.42f,.91f,.54f);
 frame(.63f,-.965f,.34f,.19f,.68f);
 const std::string ammo=combat.weapon==1?"INF":std::to_string(combat.weapon==3?combat.precisionAmmo:combat.ammo);
 glColor3f(ac[0],ac[1],ac[2]);fittedBox("AMMO",.655f,-.797f,.008f,.945f,-.835f);
 glColor3f(.98f,.96f,.88f);fittedBox(ammo,.655f,-.847f,.012f,.945f,-.931f);
 const float ammoFraction=combat.weapon==1?1.f:combat.weapon==3?float(combat.precisionAmmo)/float(std::max(1,combat.maxPrecisionAmmo)):float(combat.ammo)/float(std::max(1,combat.maxAmmo));
 meter(.655f,-.950f,.285f,ammoFraction,ac[0],ac[1],ac[2]);
 for(int slot=1;slot<=3;++slot){
  const float x=.66f,y=.69f-(slot-1)*.125f;
  const bool locked=slot==3&&!combat.precisionUnlocked;
  frame(x,y,.31f,.108f,combat.weapon==slot?.82f:.60f);
  if(combat.weapon==slot)quad(x,y,.008f,.108f,ac[0],ac[1],ac[2],.98f);
  glColor3f(locked?.48f:.92f,locked?.51f:.93f,locked?.57f:.88f);
  weaponIcon(slot,x+.066f,y+.054f,.031f);
  glColor3f(locked?.64f:ac[0],locked?.64f:ac[1],locked?.68f:ac[2]);
  fittedBox(locked?"3 LOCK":std::to_string(slot)+" READY",x+.128f,y+.083f,.008f,x+.292f,y+.025f);
 }
 // Brief non-intrusive damage feedback, no solid screen-wide opaque overlay.
 if(combat.hitFlash>0){
  const float alpha=std::min(.24f,float(combat.hitFlash)*.18f);
  quad(-1.f,-1.f,.025f,2.f,.96f,.15f,.12f,alpha);
  quad(.975f,-1.f,.025f,2.f,.96f,.15f,.12f,alpha);
 }
 if(missionVisible){
  quad(-1.f,-1.f,2.f,2.f,.012f,.018f,.027f,.76f);
  // Separate diegetic mission computer: no duplicate health/ammo/weapon counter.
  // Scaled by height and aspect, with hard text-width bounds.
  const float side=float(width)<float(height)*1.3f?.91f:.78f;
  const float left=-side+.075f,right=side-.075f;
  frame(-side,-.72f,side*2.f,1.46f,.94f);
  glColor3f(ac[0],ac[1],ac[2]);fitted("MISSION AND INTELLIGENCE",left,.62f,.018f,right);
  quad(left,.555f,right-left,.009f,ac[0],ac[1],ac[2],.85f);
  glColor3f(.71f,.80f,.85f);fitted("OPERATION BRIEF",left,.46f,.012f,right);
  glColor3f(.97f,.94f,.84f);
  fitted("FACTION: "+combat.profile.faction,left,.37f,.012f,right);
  fitted(brief,left,.28f,.011f,right);
  glColor3f(.71f,.80f,.85f);fitted("MISSION DIRECTIVES",left,.13f,.012f,right);
  glColor3f(.96f,.95f,.90f);fitted(goal,left,.04f,.012f,right);
  const std::string task=objective=="recover"?"SEARCH ROOMS AND SECURE THREE DATA CACHES":objective=="survive"?"KEEP MOVING AND AVOID FATAL DAMAGE": "ENGAGE HOSTILES AND CHECK SIDE PASSAGES";
  fitted(task,left,-.05f,.011f,right);
  glColor3f(.71f,.80f,.85f);fitted("RECOVERED INTELLIGENCE",left,-.20f,.012f,right);
  glColor3f(.93f,.92f,.85f);
  const std::string intel=objective=="recover"?"CACHES SECURED: "+std::to_string(combat.intelCollected)+" OF 3":"FIELD SUPPLIES COLLECTED: "+std::to_string(combat.pickupsCollected);
  fitted(intel,left,-.29f,.012f,right);
  glColor3f(.71f,.80f,.85f);fitted("ARMORY AND CONTROLS",left,-.41f,.012f,right);
  glColor3f(.95f,.90f,.84f);
  fitted(combat.precisionUnlocked?"PRECISION GUN: ACQUIRED":"PRECISION GUN: FIND THE PURPLE PICKUP",left,-.49f,.011f,right);
  fitted("WASD MOVE  MOUSE AIM  CLICK FIRE  1 2 3 WEAPONS",left,-.57f,.010f,right);
  glColor3f(ac[0],ac[1],ac[2]);fitted("TAB CLOSE  ESC PAUSE",left,-.65f,.010f,right);
 }
 glDisable(GL_BLEND);
 glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);
}
