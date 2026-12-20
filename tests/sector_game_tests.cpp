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
 // Direct door updates must ignore non-finite delta time without corrupting openness or connectivity.
 {
  auto probe=newGame(42);assert(!probe.doors.empty());
  const auto original=probe.doors.front();
  const auto forward=probe.world.rooms[original.room].walls[original.wall].neighbor;
  const auto reverse=probe.world.rooms[original.otherRoom].walls[original.otherWall].neighbor;
  probe.doors.front().open=true;probe.doors.front().openness=.5;
  const double openness=probe.doors.front().openness;
  for(double invalidDt : {std::numeric_limits<double>::quiet_NaN(),inf,-inf}){
   updateDoors(probe,invalidDt);
   assert(std::isfinite(probe.doors.front().openness));
   assert(probe.doors.front().openness==openness);
   assert(probe.world.rooms[original.room].walls[original.wall].neighbor==forward);
   assert(probe.world.rooms[original.otherRoom].walls[original.otherWall].neighbor==reverse);
  }
  updateDoors(probe,.05);
  assert(probe.doors.front().openness>openness);
 }
 // v0.10.5: deterministic reciprocal doors, two weapons, enemy variants and completion.
 for(unsigned seed=0;seed<200;++seed){auto d=newGame(seed);assert(structurallyConnected(d));assert(!d.doors.empty());
 for(const auto& door:d.doors){assert(!door.open);assert(d.world.rooms[door.room].walls[door.wall].neighbor==-1);assert(d.world.rooms[door.otherRoom].walls[door.otherWall].neighbor==-1);}
 // Door traversal fails closed for non-finite openness and keeps the exact finite threshold.
 for(double malformed : {std::numeric_limits<double>::quiet_NaN(),inf,-inf}){
  auto probe=d.doors.front();probe.openness=malformed;assert(doorBlocks(d,probe));
 }
 {
  auto probe=d.doors.front();probe.openness=std::nextafter(.92,0.);assert(doorBlocks(d,probe));
  probe.openness=.92;assert(!doorBlocks(d,probe));
  probe.openness=1.;assert(!doorBlocks(d,probe));
 }
 auto door=d.doors.front();d.player=door.center;d.yaw=std::atan2(door.center.y-d.world.spawn.y,door.center.x-d.world.spawn.x); // Facing constraint adjusted below.
 d.player=door.center-V{.2,0};d.yaw=0;d.keys=1;
  // Invalid interaction ranges must not consume keys or mutate any door.
  auto doorStates=[&](){std::vector<std::pair<bool,bool>> states;for(const auto& item:d.doors)states.push_back({item.open,item.locked});return states;};
  const auto beforeDoors=doorStates();const int beforeKeys=d.keys;
  for(double invalidReach : {0.,-1.,std::numeric_limits<double>::quiet_NaN(),inf}){assert(!useDoor(d,invalidReach));assert(d.keys==beforeKeys);assert(doorStates()==beforeDoors);}
  assert(useDoor(d));assert(d.doors.front().open);assert(d.world.rooms[door.room].walls[door.wall].neighbor==-1);for(int step=0;step<14;++step)tick(d,.05);assert(d.world.rooms[door.room].walls[door.wall].neighbor==door.otherRoom);
 assert(useDoor(d));assert(!d.doors.front().open);
 selectWeapon(d,1);assert(d.weapon==1);selectWeapon(d,9);assert(d.weapon==1);
 for(auto& a:d.actors)if(a.type==ActorType::Enemy)a.active=false;
 d.player=d.world.goal;tick(d,.016);assert(d.completed);
 }
 std::puts("sector game deterministic spawns, shooting, cooldown, health, ammo, tick: passed");
}
