#ifdef NDEBUG
#undef NDEBUG
#endif
#include "sector_game.hpp"
#include "sector_controls.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
int main(){using namespace sector;
 for(unsigned seed=0;seed<200;++seed){auto g=newGame(seed);assert(structurallyConnected(g));
  assert(!navigationPath(g,g.world.start,g.world.goalRoom,true).empty());
  assert(!g.doors.empty());auto& door=g.doors.front();
  assert(doorBlocks(g,door));assert(door.openness==0);
  // Test opening, collision, visibility and reciprocal wall synchronization.
  g.actors.clear();g.player=door.center-V{.2,0};g.keys=1;g.yaw=0;
  assert(useDoor(g));assert(doorBlocks(g,door));
  for(int i=0;i<14;++i)updateDoors(g,.05);
  assert(!doorBlocks(g,door));assert(g.world.rooms[door.room].walls[door.wall].neighbor==door.otherRoom);
  assert(g.world.rooms[door.otherRoom].walls[door.otherWall].neighbor==door.room);
  assert(useDoor(g)); // Player is in doorway; anti-crush reopens door.
  updateDoors(g,.05);assert(door.open);
  g.player=g.world.spawn;door.open=false;
  for(int i=0;i<15;++i)updateDoors(g,.05);
  assert(doorBlocks(g,door));assert(g.world.rooms[door.room].walls[door.wall].neighbor==-1);
  assert(g.world.rooms[door.otherRoom].walls[door.otherWall].neighbor==-1);
  // Key collection is deterministic and distinct from ammo.
  g.actors.push_back({g.player,ActorType::Key,1,true,0});collect(g);assert(g.keys>=1);
 }
 for(int i=0;i<3600;++i){double yaw=i*pi/1800.;auto f=movementVector(yaw,{true,false,false,false});auto r=movementVector(yaw,{false,false,false,true});auto l=movementVector(yaw,{false,false,true,false});assert(dot(f,forwardVector(yaw))>.999999);assert(dot(r,rightVector(yaw))>.999999);assert(dot(l,rightVector(yaw))<-.999999);assert(mouseYawDelta(5,.002)<0);assert(mousePitchDelta(-5,.002)>0);}
 std::puts("v0.10.9 navigation, synchronized doors, anti-crush, keys, 3600-angle control checks: PASS");
}
