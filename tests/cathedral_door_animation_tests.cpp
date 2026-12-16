#include "sector_game.hpp"
#include <cstdio>
#include <cstdlib>

using namespace sector;
namespace {
uint32_t seed;
size_t doorIndex;
int frame;
void require(bool ok,const char* message){
 if(!ok){std::fprintf(stderr,"seed=%u door=%zu frame=%d: %s\n",seed,doorIndex,frame,message);std::exit(1);}
}
bool decorated(const Room& r){return !r.outdoor&&(r.kind==72||r.kind==73);}

// Independent contract: collision changes at 92%, at 1.8 openness per second.
// Exercise the actual player movement and ray geometry, not just doorBlocks().
void collision(Game& g,const Door& d,double expected){
 const bool blocked=expected<.92;
 require(std::abs(d.openness-expected)<1e-10,"animation speed/clamping");
 require(doorBlocks(g,d)==blocked,"collision threshold");
 const auto& a=g.world.rooms[d.room].walls[d.wall];
 const auto& b=g.world.rooms[d.otherRoom].walls[d.otherWall];
 require(a.neighbor==(blocked?-1:d.otherRoom)&&b.neighbor==(blocked?-1:d.room),"reciprocal collision state");
 require(a.sill==b.sill&&a.lintel==b.lintel,"reciprocal aperture bounds");
 const double width=std::sqrt(len2(a.b-a.a));
 const V tangent=(a.b-a.a)*(1/width);
 V normal{-tangent.y,tangent.x};
 if(!pointInside(g.world.rooms[d.room],d.center+normal*.35))normal=normal*-1;
 for(int side:{1,-1})for(double fraction:{.0,.5,1.}){
  const int owner=side==1?d.room:d.otherRoom;
  const V p=a.a+tangent*(.24+(width-.48)*fraction);
  const V from=p+normal*(.35*side),to=p-normal*(.35*side);
  require(pointInside(g.world.rooms[owner],from),"approach outside source room");
  g.player=from;
  const V moved=movePlayer(g,to-from);
  require(blocked?locate(g.world,moved)==owner:len2(moved-to)<1e-8,"player crossing at center/jamb");
  const double z=std::max({g.world.rooms[d.room].floorAt(p),g.world.rooms[d.otherRoom].floorAt(p),a.sill})+1.65;
  require(trace(g.world,from,normal*double(-side),.7,z,owner).hit==blocked,"standing ray collision");
  if(a.lintel>0)require(trace(g.world,from,normal*double(-side),.7,a.lintel+.05,owner).hit,"header lost collision");
 }
 // Keep probes from accidentally triggering the anti-crush logic next frame.
 g.player=g.world.spawn;
}
}

int main(){
 size_t tested=0,coveredSeeds=0;
 std::vector<uint32_t> seeds;
 for(uint32_t s=0;s<64;++s)seeds.push_back(s);
 for(uint32_t s:{0x12345678u,0x80000000u,0xfffffffeu,0xffffffffu})seeds.push_back(s);
 for(auto s:seeds){
  seed=s;const auto original=newGame(seed),repeat=newGame(seed);
  require(original.doors.size()==repeat.doors.size(),"repeatable door count");
  bool covered=false;
  for(doorIndex=0;doorIndex<original.doors.size();++doorIndex){
   const auto& source=original.doors[doorIndex];const auto& same=repeat.doors[doorIndex];
   require(source.room==same.room&&source.wall==same.wall&&source.otherRoom==same.otherRoom&&source.otherWall==same.otherWall&&len2(source.center-same.center)==0&&source.locked==same.locked,"repeatable door placement");
   if(!decorated(original.world.rooms[source.room])&&!decorated(original.world.rooms[source.otherRoom]))continue;
   covered=true;++tested;
   auto g=original;g.actors.clear();auto& d=g.doors[doorIndex];
   // Isolate this door from NPC activity while retaining all generated walls,
   // including the cathedral shoulders, sills and headers.
   frame=0;collision(g,d,0);
   d.locked=false;d.open=true;
   for(frame=1;frame<=40;++frame){updateDoors(g,1./60);collision(g,d,std::min(1.,frame*.03));}
   // Occupied closing doors must reopen without changing their aperture.
   for(bool enemy:{false,true}){
    d.open=false;g.player=enemy?g.world.spawn:d.center;
    if(enemy)g.actors.push_back({d.center,ActorType::Enemy,55,true,0});
    updateDoors(g,.05);
    require(d.open&&d.openness==1,"occupied closing door must reopen");
    g.actors.clear();g.player=g.world.spawn;
   }
   d.open=false;
   for(frame=1;frame<=40;++frame){updateDoors(g,1./60);collision(g,d,std::max(0.,1.-frame*.03));}
   // Probe both sides of the exact threshold independent of frame cadence.
   for(double value:{.919999,.92,.920001}){d.openness=value;d.open=true;updateDoors(g,0);collision(g,d,value);}
   // Large elapsed time still clamps to a valid animation endpoint.
   updateDoors(g,10);collision(g,d,1);
   d.open=false;updateDoors(g,10);collision(g,d,0);
   // Reversing midway must continue from the current pose, without snapping.
   d.open=true;updateDoors(g,.2);collision(g,d,.36);
   d.open=false;updateDoors(g,.1);collision(g,d,.18);
   d.open=true;updateDoors(g,.1);collision(g,d,.36);
   // Repeat an identical irregular timestep sequence on a fresh seeded game.
   auto replay=repeat;replay.actors.clear();
   auto& replayDoor=replay.doors[doorIndex];
   d.openness=replayDoor.openness=0;
   for(bool opening:{true,false,true}){
    d.open=replayDoor.open=opening;
    for(double dt:{0.,.016,.033,.05,.2,.4}){
     updateDoors(g,dt);updateDoors(replay,dt);
     require(d.openness==replayDoor.openness&&d.open==replayDoor.open,"repeatable animation timeline");
     require(g.world.rooms[d.room].walls[d.wall].neighbor==replay.world.rooms[d.room].walls[d.wall].neighbor&&
             g.world.rooms[d.otherRoom].walls[d.otherWall].neighbor==replay.world.rooms[d.otherRoom].walls[d.otherWall].neighbor,"repeatable reciprocal collision timeline");
    }
   }
  }
  coveredSeeds+=covered;
 }
 require(tested>0&&coveredSeeds>=seeds.size()/2,"insufficient decorated cathedral door coverage");
 std::printf("cathedral doors: %zu doors across %zu/%zu repeatable seeds; animation, bidirectional collision and occupancy passed\n",tested,coveredSeeds,seeds.size());
}
