#pragma once
#include "world.hpp"
#include <vector>
#include <cmath>
#include <algorithm>
// Shared architectural solids: the renderer draws these exact boxes and the
// player collision tests their horizontal footprints. Z is vertical.
struct ArchitectureBox { double x0,z0,y0,x1,z1,y1; };
// v2.449: cheap conservative prefilter. Every architectural solid must
// satisfy at least one of these necessary conditions. This is deliberately
// an over-approximation: a false positive costs work, a false negative could
// hide collision or visible architecture.
inline bool mayHaveArchitectureSolids(const World& w,int x,int y){
 if(x<0||y<0||x>=w.width()||y>=w.height()||w.solid(x,y))return false;
 if(w.rows[y][x]!='.')return false;
 // Room columns and equipment have deterministic grid anchors.
 if((x%6==0&&y%6==0)||(x%7==3&&y%7==3))return true;
 const bool west=w.solid(x-1,y),east=w.solid(x+1,y);
 const bool north=w.solid(x,y-1),south=w.solid(x,y+1);
 // Doorways have two opposing walls; wall fixtures have one nearby wall.
 if((west&&east)||(north&&south))return true;
 if((x*13+y*19)%11==0&&(west||east||north||south))return true;
 return false;
}
inline std::vector<ArchitectureBox> architectureSolids(const World& w,int x,int y){
 std::vector<ArchitectureBox> b;
 if(!mayHaveArchitectureSolids(w,x,y))return b;
 const bool west=w.solid(x-1,y),east=w.solid(x+1,y);
 const bool north=w.solid(x,y-1),south=w.solid(x,y+1);
 // Exact matching door portal jambs and lintels.
 if(w.rows[y][x]=='.'){
  const bool rn=!w.solid(x-1,y-1)&&!w.solid(x+1,y-1);
  const bool rs=!w.solid(x-1,y+1)&&!w.solid(x+1,y+1);
  const bool rw=!w.solid(x-1,y-1)&&!w.solid(x-1,y+1);
  const bool re=!w.solid(x+1,y-1)&&!w.solid(x+1,y+1);
  if(west&&east&&!north&&!south&&(rn||rs)){
   b.push_back({double(x),.02,y+.38,x+.08,.88,y+.62});
   b.push_back({x+.92,.02,y+.38,x+1.,.88,y+.62});
   b.push_back({double(x),.88,y+.38,x+1.,.99,y+.62});
  }else if(north&&south&&!west&&!east&&(rw||re)){
   b.push_back({x+.38,.02,double(y),x+.62,.88,y+.08});
   b.push_back({x+.38,.02,y+.92,x+.62,.88,y+1.});
   b.push_back({x+.38,.88,double(y),x+.62,.99,y+1.});
  }
 }
 // Structural columns only in large open rooms. Never put them in corridors,
 // thresholds, ramps, landings or immediately next to a wall.
 if(w.rows[y][x]=='.' && x%6==0 && y%6==0){
  bool clear=true;
  for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx)
   if(w.solid(x+dx,y+dy)||w.rows[y+dy][x+dx]!='.')clear=false;
  if(clear)b.push_back({x+.38,0.,y+.38,x+.62,.98,y+.62});
 }
 // v0.9.84: purpose-specific freestanding solids, all derived from the
 // exact same deterministic footprints used for drawing, shooting and movement.
 // Restrict them to genuinely spacious indoor rooms; never occupy routes,
 // entrance tiles, elevation tiles or the guaranteed spawn/exit positions.
 if(w.rows[y][x]=='.' && x>2 && y>2 && x<w.width()-3 && y<w.height()-3
    && x%7==3 && y%7==3){
  bool room=true;
  for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx)
   if(w.solid(x+dx,y+dy)||w.rows[y+dy][x+dx]!='.')room=false;
  if(room){
   const unsigned style=(static_cast<unsigned>(x)*17u+static_cast<unsigned>(y)*31u)%3u;
   if(style==0){ // machinery: plinth and tall engine housing
    b.push_back({x+.25,0.,y+.27,x+.75,.15,y+.73});
    b.push_back({x+.33,.15,y+.33,x+.67,.77,y+.67});
   }else if(style==1){ // storage: two spaced racks with accessible aisle
    b.push_back({x+.16,0.,y+.16,x+.34,.82,y+.84});
    b.push_back({x+.66,0.,y+.16,x+.84,.82,y+.84});
   }else{ // low control console, not a full-height invisible barrier
    b.push_back({x+.20,0.,y+.24,x+.80,.48,y+.66});
    b.push_back({x+.27,.48,y+.28,x+.73,.64,y+.58});
   }
  }
 }
 // v0.9.85: small wall-side fixtures have matching rendered and physical
 // footprints. These are intentionally recessed to leave a safe center lane.
 if(w.rows[y][x]=='.' && x>1 && y>1 && x<w.width()-2 && y<w.height()-2
    && (x*13+y*19)%11==0){
  const bool ew=w.solid(x-1,y) && !w.solid(x+1,y) && !w.solid(x,y-1) && !w.solid(x,y+1);
  const bool we=w.solid(x+1,y) && !w.solid(x-1,y) && !w.solid(x,y-1) && !w.solid(x,y+1);
  const bool ns=w.solid(x,y-1) && !w.solid(x,y+1) && !w.solid(x-1,y) && !w.solid(x+1,y);
  const bool sn=w.solid(x,y+1) && !w.solid(x,y-1) && !w.solid(x-1,y) && !w.solid(x+1,y);
  if(ew)b.push_back({x+.03,.05,y+.32,x+.16,.72,y+.68});
  if(we)b.push_back({x+.84,.05,y+.32,x+.97,.72,y+.68});
  if(ns)b.push_back({x+.32,.05,y+.03,x+.68,.72,y+.16});
  if(sn)b.push_back({x+.32,.05,y+.84,x+.68,.72,y+.97});
 }
 return b;
}
// v2.438: classify genuinely wide (three-tile) openings between solid
// shoulders. This is distinct from the single-tile collision portal system.
// The middle and both neighboring cells must be walkable, with open rooms
// on both sides. Anchor only at the middle cell so beams cannot duplicate.
struct WideRoomTransition { bool valid=false; bool alongX=false; };
inline WideRoomTransition findWideRoomTransition(const World& w,int x,int y){
 WideRoomTransition result;
 if(x<3||y<3||x>=w.width()-3||y>=w.height()-3)return result;
 auto open=[&](int a,int b){return !w.solid(a,b)&&w.rows[b][a]=='.';};
 if(!open(x,y))return result;
 // Along X: a three-cell east-west gap, between solid west/east shoulders;
 // its traffic passes north/south. Check the adjoining open room on both sides.
 // v2.439: the shoulders must continue as an actual wall plane.
 // Two isolated blocks five tiles apart do NOT define a cathedral portal.
 // Require a solid return on at least one side of EACH shoulder, plus a
 // continuous walkable three-tile aperture on both sides of the threshold.
 bool alongX=w.solid(x-2,y)&&w.solid(x+2,y)&&
  (w.solid(x-2,y-1)||w.solid(x-2,y+1))&&
  (w.solid(x+2,y-1)||w.solid(x+2,y+1));
 bool alongY=w.solid(x,y-2)&&w.solid(x,y+2)&&
  (w.solid(x-1,y-2)||w.solid(x+1,y-2))&&
  (w.solid(x-1,y+2)||w.solid(x+1,y+2));
 for(int d=-1;d<=1;++d){
  alongX=alongX&&open(x+d,y)&&open(x+d,y-1)&&open(x+d,y+1);
  alongY=alongY&&open(x,y+d)&&open(x-1,y+d)&&open(x+1,y+d);
 }
 if(alongX==alongY)return result;
 result.valid=true;result.alongX=alongX;
 return result;
}
// v2.434: inspect a complete portal once, using its actual rendered solids.
// Only the precise jamb/lintel assembly qualifies; open rooms, columns,
// wall fixtures and isolated beams cannot receive doorway masonry.
struct PortalAssembly {
 bool valid=false;
 bool alongX=false;
 ArchitectureBox lintel{};
};
inline PortalAssembly findPortalAssembly(const World& w,int x,int y){
 PortalAssembly result;
 if(w.solid(x,y)||w.rows[y][x]!='.')return result;
 const bool ew=w.solid(x-1,y)&&w.solid(x+1,y)&&!w.solid(x,y-1)&&!w.solid(x,y+1);
 const bool ns=w.solid(x,y-1)&&w.solid(x,y+1)&&!w.solid(x-1,y)&&!w.solid(x+1,y);
 if(ew==ns)return result;
 const auto boxes=architectureSolids(w,x,y);
 int lintels=0,nearJambs=0,farJambs=0;
 for(const auto& b:boxes){
  const bool high=b.z0>=.875&&b.z0<=.885&&b.z1>=.985&&b.z1<=.995;
  const bool low=b.z0>=.015&&b.z0<=.025&&b.z1>=.875&&b.z1<=.885;
  if(ew){
   const bool centered=b.y0>=y+.375&&b.y0<=y+.385&&b.y1>=y+.615&&b.y1<=y+.625;
   if(high&&centered&&b.x0>=x-.005&&b.x0<=x+.005&&b.x1>=x+.995&&b.x1<=x+1.005){
    result.lintel=b;++lintels;
   }
   if(low&&centered){
    if(b.x0>=x-.005&&b.x0<=x+.005&&b.x1>=x+.075&&b.x1<=x+.085)++nearJambs;
    if(b.x0>=x+.915&&b.x0<=x+.925&&b.x1>=x+.995&&b.x1<=x+1.005)++farJambs;
   }
  }else{
   const bool centered=b.x0>=x+.375&&b.x0<=x+.385&&b.x1>=x+.615&&b.x1<=x+.625;
   if(high&&centered&&b.y0>=y-.005&&b.y0<=y+.005&&b.y1>=y+.995&&b.y1<=y+1.005){
    result.lintel=b;++lintels;
   }
   if(low&&centered){
    if(b.y0>=y-.005&&b.y0<=y+.005&&b.y1>=y+.075&&b.y1<=y+.085)++nearJambs;
    if(b.y0>=y+.915&&b.y0<=y+.925&&b.y1>=y+.995&&b.y1<=y+1.005)++farJambs;
   }
  }
 }
 result.valid=lintels==1&&nearJambs==1&&farJambs==1;
 result.alongX=ew;
 return result;
}
inline bool hasCompletePortalAssembly(const World& w,int x,int y){
 return findPortalAssembly(w,x,y).valid;
}
inline bool isPortalLintel(const World& w,int x,int y,const ArchitectureBox& b){
 const auto p=findPortalAssembly(w,x,y);
 return p.valid&&b.x0==p.lintel.x0&&b.y0==p.lintel.y0&&b.z0==p.lintel.z0&&
        b.x1==p.lintel.x1&&b.y1==p.lintel.y1&&b.z1==p.lintel.z1;
}
inline bool circleHitsBox(double x,double y,double radius,const ArchitectureBox& b){
 const double dx=x-std::clamp(x,b.x0,b.x1);
 const double dy=y-std::clamp(y,b.y0,b.y1);
 return dx*dx+dy*dy < radius*radius+1e-10;
}
