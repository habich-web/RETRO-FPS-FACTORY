#ifdef NDEBUG
#undef NDEBUG
#endif
#include "sector_game.hpp"
#include <cassert>
#include <cstdio>
using namespace sector;
static bool cathedral(const Room& r){return !r.outdoor&&(r.kind==72||r.kind==73);}
static void checkSlopedOpeningHeight(){
 for(bool opposing:{false,true})for(double slope:{-.1,.1}){
  World w;w.rooms.resize(2);
  auto& a=w.rooms[0];auto& b=w.rooms[1];
  a.kind=72;b.kind=73;a.ceil=b.ceil=15;
  a.slopeX=slope;b.slopeX=opposing?-slope:slope;
  a.walls={{{-7,0},{7,0},1,0,0,4},{{7,0},{7,4}},{{7,4},{-7,4}},{{-7,4},{-7,0}}};
  b.walls={{{7,0},{-7,0},0,0,0,2},{{-7,0},{-7,-4}},{{-7,-4},{7,-4}},{{7,-4},{7,0}}};
  boundCathedralPortals(w);
  const auto& e=a.walls[1];const auto& back=b.walls[1];
  assert(e.lintel==back.lintel&&e.sill==back.sill);
  assert(std::abs(std::sqrt(len2(e.b-e.a))-3.2)<1e-8);
  assert(a.ceil==15&&b.ceil==15&&a.slopeX==slope);
  assert(a.walls[0].material==4&&a.walls[2].material==4);
  assert(b.walls[0].material==2&&b.walls[2].material==2);
  for(int i=0;i<=16;++i){
   const V p=e.a+(e.b-e.a)*(i/16.);
   const double low=std::max({a.floorAt(p),b.floorAt(p),e.sill});
   assert(e.lintel-low<=3.6+1e-8);
   assert(e.lintel-low>=1.65);
   assert(trace(w,p+V{0,.3},{0,-1},.6,e.lintel+.01,0).hit);
   if(i>=2&&i<=14)for(int direction:{-1,1}){
    const V from=p+V{0,.3*direction},to=p-V{0,.3*direction};
    const auto& source=w.rooms[direction==1?0:1];
    assert(len2(moveSlide(w,from,to-from,.2,source.floorAt(from),1.65)-to)<1e-8);
    assert(!trace(w,from,{0,double(-direction)},.6,low+1.65).hit);
   }
  }
 }
}
static void checkCustomPortals(){
 // A rotated, wide annex boundary exercises geometry independently of seeds.
 for(double angle:{0.,.37,1.57})for(double width:{2.,15.})for(double ceiling:{2.2,15.}){
  const V tangent{std::cos(angle),std::sin(angle)},normal{-tangent.y,tangent.x};
  auto p=[&](double x,double y){return tangent*x+normal*y;};
  World w;w.rooms.resize(2);
  auto& r=w.rooms[0];auto& n=w.rooms[1];
  r.kind=72;n.kind=73;r.ceil=n.ceil=ceiling;
  r.center=p(0,2);n.center=p(0,-2);
  r.walls={{p(-width/2,0),p(width/2,0),1,0,0,4},
           {p(width/2,0),p(width/2,4)}, {p(width/2,4),p(-width/2,4)},
           {p(-width/2,4),p(-width/2,0)}};
  n.walls={{p(width/2,0),p(-width/2,0),0,.1,ceiling==2.2?2.1:3.3,2},
           {p(-width/2,0),p(-width/2,-4)}, {p(-width/2,-4),p(width/2,-4)},
           {p(width/2,-4),p(width/2,0)}};
  // Check low headers as well as sloped floors and unequal reciprocal limits.
  r.slopeX=n.slopeX=.01;
  const auto original=w;
  // Outdoor boundaries and ordinary factory seams must retain their full span.
  for(bool outdoor:{false,true}){
   auto unrelated=original;
   if(outdoor)unrelated.rooms[1].outdoor=true;
   else unrelated.rooms[0].kind=unrelated.rooms[1].kind=0;
   boundCathedralPortals(unrelated);
   for(size_t i=0;i<2;++i){
    assert(unrelated.rooms[i].walls.size()==original.rooms[i].walls.size());
    for(size_t j=0;j<original.rooms[i].walls.size();++j){
     const auto& a=unrelated.rooms[i].walls[j];const auto& b=original.rooms[i].walls[j];
     assert(len2(a.a-b.a)==0&&len2(a.b-b.b)==0);
     assert(a.neighbor==b.neighbor&&a.sill==b.sill&&a.lintel==b.lintel&&a.material==b.material);
    }
   }
  }
  boundCathedralPortals(w);
  const size_t index=width>3.2?1:0;
  const auto& e=r.walls[index];const auto& back=n.walls[index];
  assert(r.walls.size()==(width>3.2?6:4));
  assert(n.walls.size()==r.walls.size());
  assert(std::abs(std::sqrt(len2(e.b-e.a))-std::min(width,3.2))<1e-8);
  assert(len2(e.a-back.b)<1e-12&&len2(e.b-back.a)<1e-12);
  assert(e.sill==.1&&back.sill==e.sill);
  assert(e.lintel==original.rooms[1].walls[0].lintel&&back.lintel==e.lintel);
  assert(r.ceil==original.rooms[0].ceil&&n.ceil==original.rooms[1].ceil);
  for(const auto& piece:r.walls)assert(piece.material==4||piece.material==0);
  if(width>3.2){
   assert(r.walls[0].material==4&&r.walls[2].material==4);
   assert(n.walls[0].material==2&&n.walls[2].material==2);
   for(size_t shoulder:{size_t(0),size_t(2)}){
    const auto& solid=r.walls[shoulder];
    assert(solid.neighbor==-1&&solid.sill==0&&solid.lintel==0);
    const V mid=(solid.a+solid.b)*.5;
    assert(trace(w,mid+normal*.3,normal*-1,.6,1.65,0).hit);
   }
  }
  const V from=normal*.3,to=normal*-.3;
  assert(len2(moveSlide(w,from,normal*-.6,.2,r.floorAt(from),1.65)-to)<1e-8);
  assert(!trace(w,from,normal*-1,.6,1.65,0).hit);
  assert(trace(w,from,normal*-1,.6,e.lintel+.01,0).hit);
  const auto once=w;boundCathedralPortals(w);
  for(size_t i=0;i<2;++i){
   assert(w.rooms[i].walls.size()==once.rooms[i].walls.size());
   for(size_t j=0;j<w.rooms[i].walls.size();++j){
    const auto& a=w.rooms[i].walls[j];const auto& b=once.rooms[i].walls[j];
    assert(len2(a.a-b.a)<1e-20&&len2(a.b-b.b)<1e-20);
    assert(a.lintel==b.lintel&&a.sill==b.sill&&a.material==b.material&&a.neighbor==b.neighbor);
   }
  }
 }
}
static void checkPortal(const World& w,int owner,size_t index){
 const auto& r=w.rooms[owner];const auto& e=r.walls[index];const auto& n=w.rooms[e.neighbor];
 const double span=std::sqrt(len2(e.b-e.a));
 assert(span<=3.2+1e-8);
 assert(std::isfinite(e.lintel)&&e.lintel>0);
 int matches=0;
 for(const auto& back:n.walls)if(back.neighbor==owner&&len2(back.a-e.b)<1e-12&&len2(back.b-e.a)<1e-12){
  ++matches;assert(back.sill==e.sill);assert(back.lintel==e.lintel);
 }
 assert(matches==1);
 const V middle=(e.a+e.b)*.5;
 const double floor=std::max({r.floorAt(e.a),r.floorAt(e.b),n.floorAt(e.a),n.floorAt(e.b),e.sill});
 assert(e.lintel-floor>=2.4-1e-8);assert(e.lintel-floor<=3.6+1e-8);
 // Crossing at the middle must remain possible in both player and ray geometry.
 V normal{-(e.b-e.a).y/span,(e.b-e.a).x/span};
 if(!pointInside(r,middle+normal*.3))normal=normal*-1;
 const V from=middle+normal*.3,to=middle-normal*.3;
 assert(traversable(w,from,.2,r.floorAt(from),1.65));
 const V moved=moveSlide(w,from,normal*-.6,.2,r.floorAt(from),1.65);
 assert(len2(moved-to)<1e-8);
 assert(portalPass(w,owner,e,middle,r.floorAt(middle),1.65));
 const auto through=trace(w,from,normal*-1,.6,floor+1.65,owner);
 assert(!through.hit);
 // The actual lintel must stop a ray above the opening.
 const auto header=trace(w,from,normal*-1,.6,e.lintel+.1,owner);
 assert(header.hit&&header.room==owner&&header.wall==int(index));
 // Shoulders immediately next to the opening stay solid at standing height.
 for(size_t adjacent:{(index+r.walls.size()-1)%r.walls.size(),(index+1)%r.walls.size()}){
  const auto& solid=r.walls[adjacent];
  assert(solid.neighbor==-1);
  const V p=(solid.a+solid.b)*.5;
  const auto hit=trace(w,p+normal*.15,normal*-1,.3,r.floorAt(p)+1.65,owner);
  assert(hit.hit&&hit.wall==int(adjacent));
 }
}
int main(){
 checkSlopedOpeningHeight();
 checkCustomPortals();
 int portals=0,doors=0,slopes=0;
 for(unsigned seed=0;seed<200;++seed){
  const auto w=generate(seed),again=generate(seed);
  assert(connected(w));
  for(size_t i=0;i<w.rooms.size();++i){
   const auto& r=w.rooms[i];const auto& copy=again.rooms[i];
   assert(r.walls.size()==copy.walls.size());
   if(cathedral(r))assert(r.ceil>=13.5); // Preserve monumental Gothic rooms.
   for(size_t j=0;j<r.walls.size();++j){
    const auto& e=r.walls[j];const auto& same=copy.walls[j];
    assert(len2(e.a-same.a)==0&&len2(e.b-same.b)==0&&e.lintel==same.lintel);
    assert(e.material==same.material&&e.neighbor==same.neighbor);
    assert(len2(e.b-e.a)>1e-10);
    assert(len2(e.b-r.walls[(j+1)%r.walls.size()].a)<1e-12);
    if(e.neighbor<0)continue;
    const auto& n=w.rooms[e.neighbor];
    if(r.outdoor||n.outdoor||(!cathedral(r)&&!cathedral(n))){
     assert(e.lintel==0); // Unrelated open room seams keep their original envelope.
     continue;
    }
    checkPortal(w,int(i),j);++portals;
    slopes+=r.slopeX!=0||n.slopeX!=0;
   }
  }
  auto game=newGame(seed);
  for(const auto& d:game.doors){
   const auto& r=game.world.rooms[d.room];const auto& n=game.world.rooms[d.otherRoom];
   const auto& e=r.walls[d.wall];const auto& back=n.walls[d.otherWall];
   assert(doorBlocks(game,d));assert(e.neighbor==-1&&back.neighbor==-1);
   assert(len2(e.a-back.b)<1e-12&&len2(e.b-back.a)<1e-12);
   assert(len2(d.center-(e.a+e.b)*.5)<1e-12);
   assert(e.lintel==back.lintel);
  }
  for(auto& d:game.doors)d.open=true;
  updateDoors(game,1.0);
  assert(structurallyConnected(game));
  for(const auto& d:game.doors){
   const auto& r=game.world.rooms[d.room];const auto& n=game.world.rooms[d.otherRoom];
   if(!cathedral(r)&&!cathedral(n))continue;
   assert(!doorBlocks(game,d));
   assert(r.walls[d.wall].neighbor==d.otherRoom);
   assert(n.walls[d.otherWall].neighbor==d.room);
   checkPortal(game.world,d.room,size_t(d.wall));++doors;
  }
 }
 assert(portals>0&&doors>0&&slopes>0);
 std::printf("cathedral portals: %d boundaries, %d open doors, %d sloped boundaries passed\n",portals,doors,slopes);
}
