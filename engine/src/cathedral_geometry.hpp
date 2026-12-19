#pragma once
#include <algorithm>
#include <cmath>
#include <array>
#include <vector>
// Shared, deterministic Gothic vault profile for mesh, supports and lamps.
namespace cathedral {
// Renderer-only door ownership index, rebuilt from live topology once per frame.
// Retain the first geometrically valid door in source order; remember any
// additional Gothic neighbor for the corridor's threshold material.
template<class Door> struct RenderDoorMatch {
 const Door* first=nullptr;
 int neighbor=-1;
 bool gothicNeighbor=false;
};
template<class World,class Doors,class Gothic>
auto renderDoorIndex(const World& world,const Doors& doors,Gothic gothic){
 using Match=RenderDoorMatch<typename Doors::value_type>;
 std::vector<std::vector<Match>> index(world.rooms.size());
 for(std::size_t i=0;i<world.rooms.size();++i)index[i].resize(world.rooms[i].walls.size());
 const auto distance2=[](auto a,auto b){const auto d=a-b;return d.x*d.x+d.y*d.y;};
 const auto close=[&](auto a,auto b){
  return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(b.x)&&std::isfinite(b.y)&&distance2(a,b)<=.04*.04;
 };
 const auto validRoom=[&](int i){return i>=0&&static_cast<std::size_t>(i)<world.rooms.size();};
 for(const auto& door:doors){
  if(!validRoom(door.room)||!validRoom(door.otherRoom)||door.room==door.otherRoom||door.wall<0||door.otherWall<0)continue;
  const auto& a=world.rooms[door.room];const auto& b=world.rooms[door.otherRoom];
  if(static_cast<std::size_t>(door.wall)>=a.walls.size()||static_cast<std::size_t>(door.otherWall)>=b.walls.size())continue;
  const auto& av=a.walls[door.wall];const auto& bv=b.walls[door.otherWall];
  const double al=distance2(av.a,av.b),bl=distance2(bv.a,bv.b);
  if(!std::isfinite(al)||!std::isfinite(bl)||al<1e-8||bl<1e-8)continue;
  if(!((close(av.a,bv.a)&&close(av.b,bv.b))||(close(av.a,bv.b)&&close(av.b,bv.a))))continue;
  auto add=[&](int room,int wall,int other){
   auto& m=index[room][wall];
   if(!m.first){m.first=&door;m.neighbor=other;}
   const auto& neighbor=world.rooms[other];
   m.gothicNeighbor=m.gothicNeighbor||(!neighbor.outdoor&&gothic(neighbor.kind));
  };
  add(door.room,door.wall,door.otherRoom);add(door.otherRoom,door.otherWall,door.room);
 }
 return index;
}
// Positive overlap is required at a bearing; mere contact can crack with
// floating-point transforms. Shared by construction and continuity checks.
inline constexpr double bearingInset=.10;
inline constexpr double pierHalfDepth=.15;
inline constexpr double impostInset=.22;
inline constexpr double capitalHalfDepth=.22;
inline constexpr double solidSeamOverlap=.04;
inline constexpr double supportOverlap=.004;
struct SupportExtent { double low,high; };
// Upward-positive mesh coordinates: expose the rib below the lowest soffit
// sample and embed its other face above the highest sample of its footprint.
inline SupportExtent roofRibExtent(double roofLow,double roofHigh,double projection) noexcept {
 return {roofLow-projection,roofHigh+supportOverlap};
}
// The outer reveal stays within the sill footprint and behind its lip.
struct LancetReveal {
 double faceWidth, outerWidth, faceRise, outerRise, faceDepth, backDepth;
 constexpr double x(double width,double t) const {return width*(1.-t*t);}
};
inline constexpr LancetReveal lancetReveal(double half){
 return {half+.14,half+.23,.20,.29,.205,.048};
}
struct ArcadeOrder { double span,spring,rise,inset; };
inline ArcadeOrder arcadeOrder(int order) noexcept {
 return order==0?ArcadeOrder{.96,.790,.17,0.}:ArcadeOrder{.82,.798,.142,.135};
}
// Downward-positive renderer: undo the top's roof-fitting displacement in
// the depth, retaining positive overlap at the visible soffit endpoints.
inline double attachedRibDepth(double depth,double clearance,double lift,double overlap) noexcept {
 return depth+clearance+std::max(0.0,lift)+overlap;
}
// Roof-transition faces are chords of curved envelopes. Extend into the
// roof on both sides, but never below the protected portal aperture.
inline double seamBottom(double roof,double opening) noexcept {
 return std::max(opening,roof-solidSeamOverlap);
}
// Accumulate the displacement needed to seal a curved envelope against a
// straight face. Apply one displacement to both endpoints to preserve its
// slope; clamp the lower endpoints to the protected opening afterwards.
struct SeamFit {
 double lowerDrop=0.0,upperLift=0.0;
 bool include(double t,double roofLow,double roofHigh,double low0,double low1,
              double high0,double high1) noexcept {
  if(!std::isfinite(t)||t<0.0||t>1.0||!std::isfinite(roofLow)||
     !std::isfinite(roofHigh)||roofHigh<roofLow||!std::isfinite(low0)||
     !std::isfinite(low1)||!std::isfinite(high0)||!std::isfinite(high1))return false;
  // Finite endpoints can still overflow during interpolation. Keep the
  // previously accepted fit intact if a sample cannot be represented.
  const double lower=low0+(low1-low0)*t-roofLow+supportOverlap;
  const double upper=roofHigh-(high0+(high1-high0)*t)+supportOverlap;
  if(!std::isfinite(lower)||!std::isfinite(upper))return false;
  lowerDrop=std::max(lowerDrop,lower);
  upperLift=std::max(upperLift,upper);
  return true;
 }
};
inline bool verticalBearing(double shaftLow,double shaftHigh,double capitalLow,
                            double capitalHigh,double ribLow,double ribHigh) noexcept {
 return std::isfinite(shaftLow)&&std::isfinite(shaftHigh)&&
        std::isfinite(capitalLow)&&std::isfinite(capitalHigh)&&
        std::isfinite(ribLow)&&std::isfinite(ribHigh)&&
        shaftHigh>shaftLow && capitalHigh>capitalLow && ribHigh>ribLow &&
        std::min(shaftHigh,capitalHigh)-std::max(shaftLow,capitalLow)>=supportOverlap &&
        std::min(capitalHigh,ribHigh)-std::max(capitalLow,ribLow)>=supportOverlap;
}
inline bool roofWallContinuous(double roofLow,double roofHigh,double opening,
                               double faceLow,double faceHigh) noexcept {
 return std::isfinite(roofLow)&&std::isfinite(roofHigh)&&
        std::isfinite(opening)&&std::isfinite(faceLow)&&std::isfinite(faceHigh)&&
        roofHigh>=roofLow && faceLow>=opening-1e-7 && faceHigh>=faceLow &&
        faceLow<=std::max(opening,roofLow)+1e-7 &&
        faceHigh>=roofHigh-1e-7;
}
inline bool continuousBearing(double inset,double halfDepth,double ribInset,
                              double capitalDepth) noexcept {
 return std::isfinite(inset)&&std::isfinite(halfDepth)&&
        std::isfinite(ribInset)&&std::isfinite(capitalDepth)&&
        inset>=0.0 && halfDepth>inset+.01 && capitalDepth>0.0 &&
        ribInset>=inset && ribInset<inset+capitalDepth-.01;
}
// Keep the visibility decision identical for the ceiling pass and the
// decorative vault pass. A planar ceiling at r.ceil otherwise hides the
// curved vault from the player whenever the vault is drawn above it.
inline bool hasVaultCanopy(bool outdoor,int kind,int wallCount,double spanX,double spanY,double height) noexcept {
 return std::isfinite(spanX) && std::isfinite(spanY) && std::isfinite(height)
        && !outdoor && (kind==72 || kind==73) && wallCount>=4
        && spanX>=5.0 && spanY>=5.0 && height>=6.5;
}


// One deterministic bay grid shared by the wall supports, arch crowns and roof ribs.
// The bay center is the axis of a pointed arch; bay boundaries are buttress axes.
struct Bays {
 int count;
 double center(int i) const noexcept { return (double(i)+0.5)/count; }
 double boundary(int i) const noexcept { return double(i)/count; }
};
inline Bays bays(double wallLength) noexcept {
 // Non-finite or negative spans must never be cast to int (undefined/unspecified
 // behavior on some native compilers). Use a stable one-bay fallback.
 if (!std::isfinite(wallLength) || wallLength<=0.0) return {1};
 if (wallLength>=18.0) return {3};
 if (wallLength>=12.0) return {2};
 return {1};
}
inline double station(const Bays& layout,int i) noexcept {
 return -1.0+2.0*layout.boundary(i);
}
struct Profile {
 double spring, rise;
 // Cached factors preserve the original multiplication order. A boundary
 // is represented explicitly so the springline remains exactly sealed.
 struct Sample { double pointed=0.,endCap=0.; bool valid=false,boundary=false; };
 static Sample sample(double u,double v) noexcept {
  if(!std::isfinite(u)||!std::isfinite(v))return {};
  const double across=std::clamp(std::abs(u),0.0,1.0);
  const double along=std::clamp(std::abs(v),0.0,1.0);
  if(across==1.0||along==1.0)return {0.,0.,true,true};
  const double pointed=across==0.0?1.0:std::pow(1.0-across,.72);
  const double a2=along*along;
  const double endCap=along==0.0?1.0:std::pow(std::max(0.0,1.0-a2*a2*a2),.55);
  return {pointed,endCap,true,false};
 }
 double elevation(const Sample& value) const noexcept {
  if(!value.valid||!std::isfinite(spring)||!std::isfinite(rise))return 0.;
  if(value.boundary||rise==0.)return spring;
  return spring+rise*value.pointed*value.endCap;
 }
 double elevation(double u,double v) const noexcept {
  // Retain exact invalid-input and flat-profile behavior outside the lattice.
  if(!std::isfinite(u)||!std::isfinite(v)||!std::isfinite(spring)||!std::isfinite(rise))return 0.;
  if(rise==0.)return spring;
  return elevation(sample(u,v));
 }
};
// The regular sector canopy uses a fixed normalized tessellation in every
// chamber. Cache only invariant profile factors and tint inputs, not room
// heights, lighting, world coordinates, or ownership.
template<int Segments> struct CanopyLattice {
 static_assert(Segments>0);
 struct Cell { Profile::Sample left,right,bottom,top; double cyan,amber; float grain,edgeShade; };
 std::array<double,Segments+1> axis{};
 std::array<Profile::Sample,(Segments+1)*(Segments+1)> vertices{};
 std::array<Cell,Segments*Segments> panels{};
 CanopyLattice(){
  for(int i=0;i<=Segments;++i)axis[i]=-1.+2.*i/Segments;
  for(int y=0;y<=Segments;++y)for(int x=0;x<=Segments;++x)
   vertices[y*(Segments+1)+x]=Profile::sample(axis[x],axis[y]);
  for(int y=0;y<Segments;++y)for(int x=0;x<Segments;++x){
   const double mx=(axis[x]+axis[x+1])*.5,my=(axis[y]+axis[y+1])*.5;
   const int stoneId=(x/2)*73856093 ^ (y/2)*19349663;
   panels[y*Segments+x]={
    Profile::sample(std::max(-1.,mx-.04),my),
    Profile::sample(std::min(1.,mx+.04),my),
    Profile::sample(mx,std::max(-1.,my-.04)),
    Profile::sample(mx,std::min(1.,my+.04)),
    std::max(0.,1.-std::hypot(mx+.48,my-.38)*1.25),
    std::max(0.,1.-std::hypot(mx-.55,my+.38)*1.25),
    float((stoneId & 15)-7)*.0022f,
    std::clamp(float(.78+.22*(1.-std::max(std::abs(mx),std::abs(my)))),.78f,1.f)
   };
  }
 }
 const Profile::Sample& vertex(int x,int y) const noexcept {return vertices[y*(Segments+1)+x];}
 const Cell& cell(int x,int y) const noexcept {return panels[y*Segments+x];}
};
inline Profile profile(double ceiling,double floor) noexcept {
 // Non-finite room bounds must not produce invalid roof vertices.
 if (!std::isfinite(ceiling) || !std::isfinite(floor)) return {0.0,0.0};
 const double height=std::clamp(ceiling-floor,0.0,1000.0);
 // Make the spring-to-crown silhouette visible at gameplay camera angles.
 // Keep the crown below the original ceiling plane and preserve headroom.
 const double rise=std::min(5.40,height*.43);
 return {ceiling-rise-0.32,rise};
}
// Upward-positive arcade height, from the capital to the pointed crown.
inline double arcadeHeight(double spring,double rise,double t) noexcept {
 return spring+rise*std::clamp(t,0.0,1.0);
}
inline double archApex(const Profile& p) noexcept {return p.spring-1.15;}
inline double archShoulder(const Profile& p) noexcept {return p.spring-2.40;}
// Segment-wise stone voussoirs keep the arch silhouette readable from the nave.
// A pointed arch is two straight rising halves, each split into equal blocks.
struct ArchStone { double x0,x1,z0,z1; };
// A gently bowed lancet flank with a sharp crown. Fixed subdivision keeps
// surrounds bounded in both footprint and vertex cost; mirrored halves
// share the exact apex. t runs from the jamb to the crown.
struct LancetPoint { double x,z; };
inline LancetPoint lancetPoint(double halfWidth,double spring,double rise,int side,double t) noexcept {
 const double u=std::clamp(t,0.0,1.0);
 return {(side<0?-1.:1.)*halfWidth*(1.-u)*(1.+.20*u),spring+rise*u};
}
inline ArchStone archStone(double halfWidth,double shoulder,double apex,int side,int index,int count=7) noexcept {
 const int safeCount=std::clamp(count,1,4096);
 const int safeIndex=std::clamp(index,0,safeCount-1);
 const double t0=double(safeIndex)/safeCount,t1=double(safeIndex+1)/safeCount;
 return {side*halfWidth*(1.0-t0),side*halfWidth*(1.0-t1),
         shoulder+(apex-shoulder)*t0,shoulder+(apex-shoulder)*t1};
}
// A continuous diagonal rib follows the exact shared canopy surface.
// Its end points touch the springline and the central crossing boss.
struct RibPoint { double u,v,z; };
inline RibPoint diagonalRib(const Profile& vault,int cornerX,int cornerY,double t) noexcept {
 const double clamped=std::clamp(t,0.0,1.0);
 const double u=(cornerX<0?-1.0:1.0)*(1.0-clamped);
 const double v=(cornerY<0?-1.0:1.0)*(1.0-clamped);
 return {u,v,vault.elevation(u,v)};
}
inline double buttressCrown(const Profile& p) noexcept {return p.spring-.10;}
}
