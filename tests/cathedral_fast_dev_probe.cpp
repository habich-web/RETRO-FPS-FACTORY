#include "cathedral_geometry.hpp"
#include "cathedral_lighting.hpp"
#include "sector_world.hpp"
#include "architectural_visibility.hpp"
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>
#include <array>
#include <bit>
#include <cstdint>
#include <unordered_map>
using std::size_t;
void check(bool ok,const char* message){if(!ok){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
bool near(double a,double b){return std::abs(a-b)<1e-8;}
// OWNERS
struct Vertex {double x,y,z,u,v;};
std::vector<Vertex> vertices;
bool textured=false; int texture=0; double tu=0,tv=0;
bool recordingBatch=false,batchOpen=false;
int batchBegins=0;
std::array<float,3> currentColor{};
std::vector<std::array<double,10>> batchVertices;
constexpr int GL_TEXTURE_2D=1, GL_QUADS=2, GL_CULL_FACE=3;
bool culled=false;
void glEnable(int cap){if(cap==GL_TEXTURE_2D)textured=true;else if(cap==GL_CULL_FACE)culled=true;else check(false,"unknown GL capability");}
void glDisable(int cap){if(cap==GL_TEXTURE_2D)textured=false;else if(cap==GL_CULL_FACE)culled=false;else check(false,"unknown GL capability");}
bool glIsEnabled(int cap){if(cap==GL_TEXTURE_2D)return textured;if(cap==GL_CULL_FACE)return culled;check(false,"unknown GL capability");return false;}
void glBindTexture(int,int id){check(!recordingBatch||!batchOpen,"no texture change inside batch");texture=id;}
void glBegin(int){}
void glColor3f(float r,float g,float b){currentColor={r,g,b};}
void auditedBegin(int mode){if(recordingBatch){check(!batchOpen&&mode==GL_QUADS,"non-nested quad batch");batchOpen=true;++batchBegins;}}
void auditedEnd(){if(recordingBatch){check(batchOpen,"batch end has matching begin");batchOpen=false;}}
void glTexCoord2d(double u,double v){tu=u;tv=v;}
void litWallVertex(sector::V,double,float,float,float){}
void v(sector::V p,double z){
 if(recordingBatch){
  check(batchOpen,"vertex inside quad submission");
  batchVertices.push_back({p.x,p.y,z,tu,tv,currentColor[0],currentColor[1],currentColor[2],double(texture),double(textured)});
 }else{
  check(textured&&texture==17,"canopy must use stone atlas with texturing enabled");vertices.push_back({p.x,p.y,z,tu,tv});
 }
}
// The recording probe has no live diagnostic overlays. Exercise normal replay.
constexpr bool referenceDraw=false;
struct ProbeAuditState { bool enabled=false; };
ProbeAuditState architectureTrace(){return {};}
ProbeAuditState primitiveAudit(){return {};}
int activeGeometryProbe(){return 0;}
int surfaceOwnerProbe(){return 0;}
// WALL_LIGHTING
// CPU probe verifies the exact immediate-mode/reference and cached vertex
// streams. The optional GPU submission itself is covered by the separate
// production-helper recording-GL regression (test_agent_cached_wall_arrays).
// This GL-free recording sink always needs immediate-mode vertices.
bool trySubmitWallVbo(const WallMeshKey&,const std::vector<WallMeshVertex>&){return false;}
bool trySubmitCachedWallArray(const std::vector<WallMeshVertex>&){return false;}
void wallGrid(sector::V a,sector::V b,double lowA,double lowB,double hiA,double hiB,
              const std::vector<double>& wallCuts,const std::vector<double>& heightCuts,
              bool basalt,bool flatWallProbe,bool referenceDraw){
 const float r=.92f,g=.74f,bl=.55f;
 const double u=std::sqrt(sector::len2(b-a))*.32;
 const auto masonryU=[&](sector::V p,double local){return basalt?p.x*.32:local;};
 const auto bayPosition=[](sector::V p){return p.x/4.-std::floor(p.x/4.);};
 // WALL_GRID
}
void wallLightingGrid(){
 recordingBatch=true;
 for(bool basalt:{false,true})for(bool flat:{false,true})for(bool lights:{false,true}){
  roomLights.clear();if(lights)roomLights.push_back({{2.,3.},4.,.20f,.34f,.48f});
  for(bool reversed:{false,true}){
   const sector::V a=reversed?sector::V{14.,7.}:sector::V{-3.,1.};
   const sector::V b=reversed?sector::V{-3.,1.}:sector::V{14.,7.};
   const std::vector<double> xs{0.,.17,.23,.23,.5,.75,1.};
   const std::vector<double> ys{0.,.05,.24,.275,.32,.69,.76,.9,1.};
   auto capture=[&](bool ref){
    batchOpen=false;batchBegins=0;batchVertices.clear();
    wallGrid(a,b,-2.,1.,7.,14.,xs,ys,basalt,flat,ref);
    check(!batchOpen&&batchBegins==1&&!batchVertices.empty(),"wall stream complete");
    return batchVertices;
   };
   check(capture(true)==capture(false),"exact wall positions UVs and lighting under cache");
  }
 }
 // Exercise the real persistent path: unchanged second draw must hit, and
 // reference replay must bypass the persistent cache without changing output.
 staticWallMeshes.beginLevel(100,200);
 roomLights={{{2.,3.},4.,.20f,.34f,.48f}};
 const std::vector<double> xs{0.,.1,.2,.3,.4,.5,.6,.7,.8,.9,1.};
 const std::vector<double> ys{0.,.1,.2,.3,.4,.5,.6,.7,.8,.9,1.};
 auto capture=[&](bool ref,bool flat=false,double high=12.){
  batchOpen=false;batchBegins=0;batchVertices.clear();
  wallGrid({-3.,1.},{14.,7.},-2.,1.,7.,high,xs,ys,true,flat,ref);
  check(!batchOpen&&batchBegins==1&&!batchVertices.empty(),"persistent wall stream complete");
  return batchVertices;
 };
 const auto reference=capture(true);
 check(staticWallMeshes.hits==0&&staticWallMeshes.builds==0,"reference bypasses persistent mesh");
 check(capture(false)==reference&&staticWallMeshes.builds==1,"first actual grid memoized exactly");
 check(capture(false)==reference&&staticWallMeshes.hits==1,"second draw reuses full identical mesh");
 staticWallMeshes.beginLevel(100,200);
 check(capture(false)==reference&&staticWallMeshes.hits==2,"same level retains mesh across frames");
 roomLights[0].red=.74f;
 check(capture(false)==capture(true)&&staticWallMeshes.builds==2,"changed lamp cannot reuse prior color");
 check(capture(false,true)==capture(true,true)&&staticWallMeshes.builds==3,"flat probe is separate cache input");
 check(capture(false,false,13.)==capture(true,false,13.)&&staticWallMeshes.builds==4,"mutated sloped endpoint cannot reuse geometry");
 staticWallMeshes.beginLevel(100,201);
 check(staticWallMeshes.vertices()==0&&staticWallMeshes.hits==0&&staticWallMeshes.builds==0,"new level clears mesh cache");
 StaticWallMeshCache limited(4,1);
 std::vector<WallMeshVertex> vertices(4);
 limited.retain({1},vertices);
 check(limited.vertices()==4&&limited.find({1})&&!limited.canReserve(1),"cache has a strict entry/vertex budget");
 limited.retain({2},vertices);
 check(!limited.find({2})&&limited.vertices()==4,"full cache gracefully rejects new meshes");
 // Dense grid: 48 x 30 cells, same four vertices/cell, 49 x 31 unique
 // shades rather than 5760 evaluations. Test rolling columns + row fallback.
 WallLightingGridCache cache;
 size_t count=0;
 for(size_t i=0;i<48;++i)for(size_t j=0;j<30;++j){
  for(const auto rc:{std::pair{i,j},std::pair{i+1,j},std::pair{i+1,j+1},std::pair{i,j+1}}){
   auto value=cache.sample(rc.first,rc.second,false,[&](){++count;return std::array<float,3>{float(rc.first),float(rc.second),.25f};});
   check(value[0]==float(rc.first)&&value[1]==float(rc.second),"column stamp and row identity");
  }
 }
 check(count==49*31,"one lighting evaluation per shared grid point");
 auto fallback=cache.sample(0,40,false,[](){return std::array<float,3>{1.,2.,3.};});
 check(fallback[2]==3.f,"larger future row count safely falls back");
 recordingBatch=false;
}
void mesh(double minX,double maxX,double minY,double maxY,const sector::Room& r){
 struct {int basalt=17,ceiling=23;} art;
 const double sx=maxX-minX,sy=maxY-minY;
 // MESH
}
void springline(double cx,double cy,double ex,double ey,const sector::Room& r,bool referenceDraw){
 constexpr int segments=32;
 const auto vault=cathedral::profile(r.ceil,r.floor);
 const auto elevation=[&](double u,double vv){return vault.elevation(u,vv);};
 // SPRINGLINE_BATCH
}
void thresholdJoints(const sector::Room& r,double spanLength,bool referenceDraw){
 struct {int cathedralFloorAlt=33;} art;
 const auto& wall=r.walls[0];
 const auto span=wall.b-wall.a;
 const sector::V inward{0,1};
 const double distances[]={.06,.20,1.12,1.32};
 const int blockCount=std::clamp(static_cast<int>(std::ceil(spanLength/1.15)),1,12);
 // THRESHOLD_BATCH
}
void batching(){
 recordingBatch=true;
 const auto capture=[&](auto draw,bool reference,bool isTextured){
  batchOpen=false;batchBegins=0;batchVertices.clear();textured=isTextured;texture=0;tu=tv=0;currentColor={};
  draw(reference);
  check(!batchOpen&&batchVertices.size()%4==0,"complete balanced quad batches");
  return std::pair{batchBegins,batchVertices};
 };
 for(double floor:{-3.,0.,5.})for(double height:{7.,12.,30.}){
  sector::Room r;r.floor=floor;r.ceil=floor+height;
  auto draw=[&](bool ref){springline(3.,7.,6.,11.,r,ref);};
  auto ref=capture(draw,true,false),opt=capture(draw,false,false);
  check(ref.first==128&&opt.first==1&&ref.second.size()==512,"springline replaces 128 submissions with one");
  check(ref.second==opt.second,"springline complete vertex/material stream identical");
 }
 for(double span:{.7,2.4,8.,20.})for(bool malformed:{false,true}){
  sector::Room r;r.walls={{{0,0},{span,0}}};r.floor=1.;r.slopeX=.12;r.slopeY=.02;
  if(malformed)r.floor=std::numeric_limits<double>::quiet_NaN();
  auto draw=[&](bool ref){thresholdJoints(r,span,ref);};
  auto ref=capture(draw,true,true),opt=capture(draw,false,true);
  check(ref.second==opt.second,"threshold joint vertices, UV, tint and texture exactly preserved");
  check(opt.first==(ref.first>0?1:0),"threshold batched once or omitted if no valid joints");
 }
 recordingBatch=false;
}
struct Box {double x0,z0,y0,x1,z1,y1;};
std::vector<Box> boxes;
void emitArchitecturalTexturedBox(double x0,double z0,double y0,double x1,double z1,double y1){
 check(textured&&texture==31,"molding emitted in textured material batch");
 check(x1>x0&&y1>y0&&z1>z0,"positive molding volume");
 check(z0>=.97&&z1<=1.01,"molding stays overhead, outside doorway");
 boxes.push_back({x0,z0,y0,x1,z1,y1});
}
void molding(int mask,int owner,bool outside,double distanceSquared,bool visible=true,bool preserveAllOrnaments=false){
 int x=1,y=1,roofWidth=3,roofHeight=3,roofOwner=owner,material=0;
 float sectorLight=1; int materialTextures[]={0,0,31};
 bool ornamentalTilePotentiallyVisible=visible;
 std::array<int,9> resolvedRoof;resolvedRoof.fill(9);
 if(mask&1)resolvedRoof[3]=0;if(mask&2)resolvedRoof[5]=0;
 if(mask&4)resolvedRoof[1]=0;if(mask&8)resolvedRoof[7]=0;
 int w=0;auto outdoor=[&](int,int,int){return outside;};
 ArchitecturalDetailView detailView(std::tan(75.0*3.141592653589793/360.0),16.0/9.0,0.0);
 auto ornamentVisible=[&](CathedralOrnament ornament){return detailView.ornamentVisible(ornament,2,0,distanceSquared,preserveAllOrnaments) && ornamentalTilePotentiallyVisible;};
 // MOLDING
 }
}
struct OrderedArchitectureBatch {};
struct WallAuditScope {WallAuditScope(int,int,int,const char*){}};
bool isDoorWall(int,size_t wi,const std::vector<int>& doors){return std::find(doors.begin(),doors.end(),int(wi))!=doors.end();}
int facade(const sector::Room& r,bool tall,const std::vector<int>& doors){
 int index=0,count=0;
 if(tall){
 // TALL
 ++count;
 }}
 }else{
 // LEGACY
 ++count;
 }}
 }
 return count;
}
sector::Room room(){sector::Room r;r.kind=72;r.ceil=12;r.walls={{{0,0},{12,0}},{{12,0},{12,10}},{{12,10},{0,10}},{{0,10},{0,0}}};return r;}
void supports(){
 using namespace cathedral;
 check(continuousBearing(bearingInset,pierHalfDepth,impostInset,capitalHalfDepth),"wall supports overlap the backing and rib feet");
 check(!continuousBearing(.18,.15,.30,.22),"detached shaft regression rejected");
 check(!continuousBearing(.10,.15,.40,.22),"disconnected rib foot rejected");
 check(!continuousBearing(.15,.15,.22,.22),"contact without overlap rejected");
 for(double length:{4.8,6.,12.,18.,30.}){
  auto layout=bays(length);
  for(int i=0;i<layout.count;++i){
   check(layout.center(i)>layout.boundary(i)&&layout.center(i)<layout.boundary(i+1),"arch centered between supports");
   for(int side:{-1,1})for(int k=0;k<7;++k){
    auto a=archStone(length/layout.count*.3,3,5,side,k);
    check(a.z1>a.z0&&std::abs(a.x1)<std::abs(a.x0),"voussoirs ascend toward apex");
    if(k<6){auto b=archStone(length/layout.count*.3,3,5,side,k+1);check(near(a.x1,b.x0)&&near(a.z1,b.z0),"adjacent arch stones meet continuously");}
   }
  }
 }
}
void doorLookup(){
 struct Door {int room,wall,otherRoom,otherWall; double openness=0;};
 const auto gothic=[](int kind){return kind>=72&&kind<=79;};
 sector::World w;w.rooms.assign(5,room());
 w.rooms[0].kind=1;w.rooms[1].kind=1;w.rooms[2].kind=79;
 w.rooms[3].outdoor=true;
 std::swap(w.rooms[2].walls[0].a,w.rooms[2].walls[0].b);
 w.rooms[4].walls[0].a.x+=1.; // invalid matching geometry
 std::vector<Door> doors={
  {-1,0,1,0},{0,0,4,0},{0,0,1,0,.2},{0,0,2,0,.8},{0,0,3,0},
  {0,500,2,0},{0,1,0,1},{0,2,2,2},{2,3,1,3}
 };
 // Independent reference: the former per-wall scan, preserving original order.
 auto oldValid=[&](const Door& d,size_t i,size_t wi){
  int adjacent=-1,remote=-1;
  if(d.room==int(i)&&d.wall==int(wi)){adjacent=d.otherRoom;remote=d.otherWall;}
  else if(d.otherRoom==int(i)&&d.otherWall==int(wi)){adjacent=d.room;remote=d.wall;}
  if(adjacent<0||adjacent==int(i)||size_t(adjacent)>=w.rooms.size()||remote<0||size_t(remote)>=w.rooms[adjacent].walls.size())return -1;
  const auto& a=w.rooms[i].walls[wi];const auto& b=w.rooms[adjacent].walls[remote];
  const auto al=sector::len2(a.b-a.a),bl=sector::len2(b.b-b.a);
  if(!std::isfinite(al)||!std::isfinite(bl)||al<1e-8||bl<1e-8)return -1;
  const auto close=[](sector::V x,sector::V y){
   return std::isfinite(x.x)&&std::isfinite(x.y)&&std::isfinite(y.x)&&std::isfinite(y.y)&&sector::len2(x-y)<=.04*.04;
  };
  return ((close(a.a,b.a)&&close(a.b,b.b))||(close(a.a,b.b)&&close(a.b,b.a)))?adjacent:-1;
 };
 const auto verify=[&](){
  const auto index=cathedral::renderDoorIndex(w,doors,gothic);
  for(size_t i=0;i<w.rooms.size();++i)for(size_t wi=0;wi<w.rooms[i].walls.size();++wi){
   const Door* first=nullptr;int neighbor=-1;bool threshold=false;
   for(const auto& d:doors){
    int other=oldValid(d,i,wi);
    if(other<0)continue;
    if(!first){first=&d;neighbor=other;}
    threshold=threshold||(!w.rooms[other].outdoor&&gothic(w.rooms[other].kind));
   }
   const auto& match=index[i][wi];
   check(first==match.first&&neighbor==match.neighbor&&threshold==match.gothicNeighbor,"door index preserves first owner and every Gothic threshold");
  }
  return index;
 };
 auto index=verify();
 check(index[0][0].first==&doors[2]&&index[0][0].gothicNeighbor,"duplicate valid Gothic record retains threshold and first owner");
 doors[2].openness=.67;check(index[0][0].first->openness==.67,"door animation remains live, not copied");
 w.rooms[1].walls[0].a.x+=2.;index=verify();
 check(index[0][0].first==&doors[3],"each rebuild rejects changed topology");
 w.rooms[2].walls[0].a.x=std::numeric_limits<double>::quiet_NaN();verify();
 w.rooms[2].walls[2].b=w.rooms[2].walls[2].a;verify();
}
void ownership(){
 for(double height:{5.99,6.,7.99,8.,12.})for(int kind:{0,72,73})for(bool outside:{false,true}){
  auto r=room();r.ceil=height;r.kind=kind;r.outdoor=outside;
  bool eligible=!outside&&(kind==72||kind==73);
  check(facade(r,true,{})==(eligible&&height>=8?4:0),"tall facade owns only monumental heights");
  check(facade(r,false,{})==(eligible&&height>=6&&height<8?4:0),"legacy arcade never overlaps tall facade");
  r.walls[0].neighbor=1;
  int expected=eligible&&height>=8?2:0;
  check(facade(r,true,{1})==expected,"portal and moving door excluded from facade");
  check(facade(r,false,{1})==(eligible&&height>=6&&height<8?2:0),"portal and door excluded from legacy arcade");
 }
 auto r=room();check(roomHasVaultCanopy(r)&&!roomUsesAdaptiveVault(r),"one rectangular vault owner");
 for(int kind: {0,71,72,73,74,79})for(bool outside:{false,true}){
  r=room();r.kind=kind;r.outdoor=outside;
  check(!(roomHasVaultCanopy(r)&&roomUsesAdaptiveVault(r)),"ceiling owners mutually exclusive");
  if(outside||kind<72)check(!roomHasVaultCanopy(r)&&!roomUsesAdaptiveVault(r),"ordinary/outdoor rooms have no cathedral owner");
 }
 r=room();r.walls[1].a.x=11;check(!roomHasVaultCanopy(r),"broken rectangle rejected");
 r=room();r.ceil=6.49;check(!roomHasVaultCanopy(r),"low room retains ceiling");
 r=room();r.walls[0].a.x=std::numeric_limits<double>::quiet_NaN();check(!roomHasVaultCanopy(r)&&!roomUsesAdaptiveVault(r),"invalid room never suppresses planar fallback");
}
void latticeProfile(){
 const cathedral::CanopyLattice<32> lattice;
 auto legacy=[](cathedral::Profile p,double u,double v){
  const double a=std::clamp(std::abs(u),0.,1.),b=std::clamp(std::abs(v),0.,1.);
  if(a==1.||b==1.||p.rise==0.)return p.spring;
  const double pointed=a==0.?1.:std::pow(1.-a,.72),b2=b*b;
  const double cap=b==0.?1.:std::pow(std::max(0.,1.-b2*b2*b2),.55);
  return p.spring+p.rise*pointed*cap;
 };
 for(double floor:{-3.,0.,15.})for(double h:{6.5,12.,24.}){
  auto p=cathedral::profile(floor+h,floor);
  for(int y=0;y<=32;++y)for(int x=0;x<=32;++x){
   check(p.elevation(lattice.vertex(x,y))==legacy(p,lattice.axis[x],lattice.axis[y]),"cached grid matches legacy elevation exactly");
  }
  for(int y=0;y<32;++y)for(int x=0;x<32;++x){
   const auto& cell=lattice.cell(x,y);
   const double mx=(lattice.axis[x]+lattice.axis[x+1])*.5,my=(lattice.axis[y]+lattice.axis[y+1])*.5;
   check(p.elevation(cell.left)==legacy(p,std::max(-1.,mx-.04),my),"left facet height unchanged");
   check(p.elevation(cell.right)==legacy(p,std::min(1.,mx+.04),my),"right facet height unchanged");
   check(p.elevation(cell.bottom)==legacy(p,mx,std::max(-1.,my-.04)),"bottom facet height unchanged");
   check(p.elevation(cell.top)==legacy(p,mx,std::min(1.,my+.04)),"top facet height unchanged");
   check(cell.cyan==std::max(0.,1.-std::hypot(mx+.48,my-.38)*1.25)&&cell.amber==std::max(0.,1.-std::hypot(mx-.55,my+.38)*1.25),"cached tint unchanged");
   check(cell.edgeShade==std::clamp(float(.78+.22*(1.-std::max(std::abs(mx),std::abs(my)))),.78f,1.f),"cached edge shade unchanged");
  }
 }
}
void ownershipCache(){
 // Compare cached results to the independent uncached computation for each room.
 auto a=room(), b=room();b.outdoor=true;
 {
  VaultOwnershipScope scope;
  check(roomHasVaultCanopy(a)&&!roomUsesAdaptiveVault(a),"cached rectangular owner");
  check(!roomHasVaultCanopy(b)&&!roomUsesAdaptiveVault(b),"cached outdoor fallback");
  check(vaultOwnershipFrame.canopy.size()==2&&vaultOwnershipFrame.adaptive.size()==2,"cache stores both positive and negative decisions by room");
  check(roomHasVaultCanopy(a)==computeRoomHasVaultCanopy(a)&&roomUsesAdaptiveVault(a)==computeRoomUsesAdaptiveVault(a),"cached and direct decisions agree");
 }
 check(!vaultOwnershipFrame.active,"render scope releases ownership cache");
 a.outdoor=true;b.outdoor=false;
 check(!roomHasVaultCanopy(a)&&roomHasVaultCanopy(b),"out-of-render queries observe changed rooms");
 {
  VaultOwnershipScope scope;
  check(vaultOwnershipFrame.canopy.empty()&&vaultOwnershipFrame.adaptive.empty(),"next render invalidates cached ownership");
  check(!roomHasVaultCanopy(a)&&!roomUsesAdaptiveVault(a),"next render sees changed outdoors");
  check(roomHasVaultCanopy(b)&&!roomUsesAdaptiveVault(b),"next render sees changed indoor room");
 }
}
void profile(){
 for(double h:{6.5,8.,12.,24.}){
  auto p=cathedral::profile(h,0);
  check(near(p.elevation(0,0),h-.32),"crown stays below ceiling");
  check(p.spring>1.8,"vault preserves player headroom");
  for(int i=0;i<=100;++i){double t=i/100.;
   check(near(p.elevation(-t,.3),p.elevation(t,.3)),"symmetric pointed profile");
   check(near(p.elevation(1,t),p.spring)&&near(p.elevation(t,1),p.spring),"all four boundaries seal at springline");
   if(i<100)check(p.elevation(t,0)>p.elevation(t+.01,0),"strictly rising halves meet at apex");
  }
 }
}
void canopy(){
 for(double floor:{0.,3.})for(double height:{6.5,12.,24.})for(double width:{5.,12.,19.}){
 vertices.clear();textured=false;texture=0;
 auto r=room();r.floor=floor;r.ceil=floor+height;
 const double minX=-3.,maxX=minX+width,minY=2.,maxY=12.;
 culled=(floor==0.);
 const bool originalCull=culled;
 mesh(minX,maxX,minY,maxY,r);
 check(culled==originalCull,"canopy restores culling state");
 check(!vertices.empty()&&vertices.size()%4==0,"complete canopy quads");
 double area=0;auto p=cathedral::profile(r.ceil,r.floor);
 for(size_t i=0;i<vertices.size();i+=4){
  auto a=vertices[i],b=vertices[i+1],c=vertices[i+2],d=vertices[i+3];
  check(near(a.x,d.x)&&near(b.x,c.x)&&near(a.y,b.y)&&near(c.y,d.y),"rectangular tessellation cells");
  check(b.x>a.x&&d.y>a.y,"consistent nondegenerate winding");area+=(b.x-a.x)*(d.y-a.y);
  for(size_t j=i;j<i+4;++j){auto q=vertices[j];
   check(q.x>=minX&&q.x<=maxX&&q.y>=minY&&q.y<=maxY,"mesh stays inside room");
   check(near(q.z,p.elevation((q.x-minX)/width*2-1,(q.y-minY)/10*2-1)),"mesh follows shared vault profile");
   check(near(q.u,(q.x-minX)/width*6)&&near(q.v,(q.y-minY)/10*6),"continuous stone UV coordinates");
  }
 }
 check(near(area,width*10),"single canopy covers entire room footprint exactly once");
 for(size_t i=0;i<vertices.size();i+=4)for(size_t j=i+4;j<vertices.size();j+=4){
  auto a=vertices[i],b=vertices[i+2],c=vertices[j],d=vertices[j+2];
  check(std::min(b.x,d.x)<=std::max(a.x,c.x)+1e-9||std::min(b.y,d.y)<=std::max(a.y,c.y)+1e-9,"canopy cells never overlap");
 }
 }
}
void trim(){
 for(int mask=0;mask<16;++mask){boxes.clear();molding(mask,9,false,4);
  check(boxes.empty()==(mask==0),"only corridor-facing roof edges emit molding");
  for(auto b:boxes)check(b.x0>=1&&b.x1<=2&&b.y0>=1&&b.y1<=2,"molding contained in owning tile");
  for(size_t i=0;i<boxes.size();++i)for(size_t j=i+1;j<boxes.size();++j){auto a=boxes[i],b=boxes[j];
   // Scoring is intentionally embedded in its backing stone. Corner
   // ownership applies to stones in the same course, not that relief.
   if(!near(a.z0,b.z0)||!near(a.z1,b.z1))continue;
   check(std::min(a.x1,b.x1)<=std::max(a.x0,b.x0)+1e-9||std::min(a.y1,b.y1)<=std::max(a.y0,b.y0)+1e-9||std::min(a.z1,b.z1)<=std::max(a.z0,b.z0)+1e-9,"molding corners have no overlapping solid volumes");
  }
 }
 for(int mode=0;mode<4;++mode){boxes.clear();molding(15,mode==0?0:9,mode==1,mode==2?401:4,mode!=3);check(boxes.empty(),"ownership, outdoors, distance and visibility gate trim");}
 boxes.clear();molding(15,9,false,401,true,true);check(!boxes.empty(),"full ornament mode preserves distant trim");
}
int main(int argc,char** argv){check(argc==2,"case required");std::string c=argv[1];
 if(c=="molding")trim();else if(c=="profile"){profile();latticeProfile();}else if(c=="ownership"){ownership();doorLookup();ownershipCache();}else if(c=="mesh"){canopy();batching();wallLightingGrid();}else if(c=="supports")supports();else check(false,"unknown case");
 std::printf("PASS cathedral behavior: %s\n",argv[1]);
}
