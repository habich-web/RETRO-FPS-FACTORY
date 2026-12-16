#ifdef NDEBUG
#undef NDEBUG
#endif
#include "sector_world.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <cstdio>
#include <set>
#include <sstream>
#include <iomanip>
#include <queue>
using namespace sector;
static std::string signature(const World& w){std::ostringstream s;s<<std::setprecision(17);for(const auto& r:w.rooms){s<<r.floor<<','<<r.ceil<<','<<r.outdoor<<';';for(auto& e:r.walls)s<<e.a.x<<','<<e.a.y<<','<<e.b.x<<','<<e.b.y<<','<<e.neighbor<<';';}return s.str();}
static void check(const World& w){
 assert(w.rooms.size()>=8);assert(connected(w));assert(w.goalRoom>=0);
 assert(locate(w,w.spawn)==w.start);assert(locate(w,w.goal)==w.goalRoom);
 assert(traversable(w,w.spawn,.2,0,1.65));
 int portals=0,angled=0,outdoor=0;double lo=1e9,hi=-1e9;
 for(size_t i=0;i<w.rooms.size();++i){auto& r=w.rooms[i];assert(r.walls.size()>=3);assert(r.ceil-r.floor>=1.65);outdoor+=r.outdoor;lo=std::min(lo,r.ceil);hi=std::max(hi,r.ceil);
  for(auto& e:r.walls){assert(len2(e.b-e.a)>1e-8);if(std::abs(e.a.x-e.b.x)>1e-7&&std::abs(e.a.y-e.b.y)>1e-7)++angled;
   if(e.neighbor>=0){++portals;assert(e.neighbor<(int)w.rooms.size());bool reverse=false;for(auto& back:w.rooms[e.neighbor].walls){if(back.neighbor==(int)i&&len2(back.a-e.b)<1e-12&&len2(back.b-e.a)<1e-12)reverse=true;}if(!reverse){std::fprintf(stderr,"BAD seed? room %zu to %d edge (%.2f %.2f)-(%.2f %.2f)\n",i,e.neighbor,e.a.x,e.a.y,e.b.x,e.b.y);std::abort();}}
  }
 }
 assert(portals>=14);assert(angled>=10);assert(hi-lo>.5);
 // Every consecutive spine portal is physically passable at standing eye height.
 auto h=trace(w,w.spawn,{1,0},1000,1.6,w.start);assert(h.hit);assert(h.distance>12);
 auto high=trace(w,w.spawn,{1,0},1000,50,w.start);assert(high.hit&&high.distance<h.distance);
 V p=w.spawn;for(int i=0;i<2000;++i)p=moveSlide(w,p,{.055,0},.2,0,1.65);
 assert(p.x>w.spawn.x+10);assert(locate(w,p)>=0);
}
int main(){
 // Legacy movement/trace assertions require the original first-room spawn.
 // Production visual-QA mode intentionally selects a landmark cathedral hall.
#ifdef _WIN32
 _putenv_s("RFF_NORMAL_SPAWN", "1");
#else
 setenv("RFF_NORMAL_SPAWN", "1", 1);
#endif
 double t=0,u=0;assert(raySeg({0,0},{1,0},{2,-1},{2,1},t,u));assert(std::abs(t-2)<1e-8);assert(!raySeg({0,0},{1,0},{2,1},{3,1},t,u));assert(distSeg({1,1},{0,0},{2,0})>.99);
 std::set<std::string> unique;for(unsigned seed=0;seed<200;++seed){auto a=generate(seed),b=generate(seed);assert(signature(a)==signature(b));check(a);unique.insert(signature(a));}assert(unique.size()>190);
 // Verify the default visual-QA spawn independently, without imposing the legacy start-room invariant.
#ifdef _WIN32
 _putenv_s("RFF_NORMAL_SPAWN", "");
#else
 unsetenv("RFF_NORMAL_SPAWN");
#endif
 for(unsigned seed=0;seed<200;++seed){auto w=generate(seed);int room=locate(w,w.spawn);assert(room>=0);assert(room<(int)w.rooms.size());assert(traversable(w,w.spawn,.2,w.rooms[room].floorAt(w.spawn),1.65));}
 std::puts("sector procedural geometry, reciprocal portals, movement, ray trace, connectivity and determinism: passed");}
