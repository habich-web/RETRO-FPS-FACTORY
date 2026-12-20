#ifdef NDEBUG
#undef NDEBUG
#endif
#include "sector_game.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
using namespace sector;
int main(){
 const double inf=std::numeric_limits<double>::infinity();
 for(double dt : {std::numeric_limits<double>::quiet_NaN(),inf,-inf,-1.,0.,.016,1.}){
  auto game=newGame(42);
  game.worldTime=2.;
  game.fireCooldown=game.reloadTimer=.5;
  const double elapsed=dt==1. ? .05 : dt==.016 ? .016 : 0.;
  tick(game,dt);
  assert(game.worldTime==2.+elapsed);
  assert(game.fireCooldown==.5-elapsed);
  assert(game.reloadTimer==.5-elapsed);
  for(const auto& actor:game.actors){
   assert(std::isfinite(actor.animation));
   assert(std::isfinite(actor.cooldown));
  }
 }
 for(unsigned seed=0;seed<200;++seed){auto a=newGame(seed),b=newGame(seed);
  assert(structurallyConnected(a));assert(a.actors.size()==b.actors.size());assert(a.ammo==60&&a.health==100);
  for(size_t i=0;i<a.actors.size();++i){assert(a.actors[i].position.x==b.actors[i].position.x);assert(a.actors[i].position.y==b.actors[i].position.y);}
  tick(a,.016);assert(a.health>=0&&a.health<=100);
 }
 auto g=newGame(42);g.actors.clear();g.yaw=0;
 auto p=g.player;g.actors.push_back({{p.x+2,p.y},ActorType::Enemy,25,true,0});
 assert(fire(g));assert(g.ammo==59);assert(g.kills==1);assert(!g.actors[0].active);
 assert(!fire(g));for(int i=0;i<5;++i)tick(g,.05);assert(fire(g));
 g.health=60;g.actors.push_back({p,ActorType::Health,1,true,0});collect(g);assert(g.health==90&&g.pickups==1);
 g.actors.push_back({p,ActorType::Ammo,1,true,0});int ammo=g.ammo;collect(g);assert(g.ammo==ammo+20&&g.pickups==2);
 // v0.10.5: deterministic reciprocal doors, two weapons, enemy variants and completion.
 for(unsigned seed=0;seed<200;++seed){auto d=newGame(seed);assert(structurallyConnected(d));assert(!d.doors.empty());
 for(const auto& door:d.doors){assert(!door.open);assert(d.world.rooms[door.room].walls[door.wall].neighbor==-1);assert(d.world.rooms[door.otherRoom].walls[door.otherWall].neighbor==-1);}
 auto door=d.doors.front();d.player=door.center;d.yaw=std::atan2(door.center.y-d.world.spawn.y,door.center.x-d.world.spawn.x); // Facing constraint adjusted below.
 d.player=door.center-V{.2,0};d.yaw=0;d.keys=1;assert(useDoor(d));assert(d.doors.front().open);assert(d.world.rooms[door.room].walls[door.wall].neighbor==-1);for(int step=0;step<14;++step)tick(d,.05);assert(d.world.rooms[door.room].walls[door.wall].neighbor==door.otherRoom);
 assert(useDoor(d));assert(!d.doors.front().open);
 selectWeapon(d,1);assert(d.weapon==1);selectWeapon(d,9);assert(d.weapon==1);
 for(auto& a:d.actors)if(a.type==ActorType::Enemy)a.active=false;
 d.player=d.world.goal;tick(d,.016);assert(d.completed);
 }
 for(double dt : {std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity(),-std::numeric_limits<double>::infinity()}){
  auto d=newGame(42);
  assert(!d.doors.empty());
  auto door=d.doors.front();
  double opennessBefore=door.openness;
  int neighborBefore=d.world.rooms[door.room].walls[door.wall].neighbor;
  int otherNeighborBefore=d.world.rooms[door.otherRoom].walls[door.otherWall].neighbor;
  updateDoors(d,dt);
  assert(d.doors.front().openness==opennessBefore);
  assert(std::isfinite(d.doors.front().openness));
  assert(d.world.rooms[door.room].walls[door.wall].neighbor==neighborBefore);
  assert(d.world.rooms[door.otherRoom].walls[door.otherWall].neighbor==otherNeighborBefore);
 }
 {
  auto d=newGame(42);
  assert(!d.doors.empty());
  auto& door=d.doors.front();
  door.open=true;
  door.openness=0.0;
  updateDoors(d,0.1);
  assert(d.doors.front().openness>0.0);
  assert(std::isfinite(d.doors.front().openness));
 }
 std::puts("sector game deterministic spawns, shooting, cooldown, health, ammo, tick: passed");
}
