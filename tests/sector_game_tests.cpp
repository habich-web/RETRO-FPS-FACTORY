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
 // Invalid weapon indices must be rejected before touching any combat state.
 for(int invalidWeapon : {-1,2}){
  auto invalid=newGame(42);
  invalid.weapon=invalidWeapon;
  invalid.lastShotHit=true;
  invalid.fireCooldown=.23;
  invalid.reloadTimer=.31;
  invalid.recoil=.42;
  invalid.muzzleFlash=.17;
  const int ammoBefore=invalid.ammo;
  const auto weaponAmmoBefore=invalid.weaponAmmo;
  const auto magazinesBefore=invalid.magazines;
  const double cooldownBefore=invalid.fireCooldown;
  const double reloadBefore=invalid.reloadTimer;
  const double recoilBefore=invalid.recoil;
  const double flashBefore=invalid.muzzleFlash;
  const bool hitBefore=invalid.lastShotHit;
  const auto actorsBefore=invalid.actors;
  assert(!fire(invalid));
  assert(invalid.ammo==ammoBefore);
  assert(invalid.weaponAmmo==weaponAmmoBefore);
  assert(invalid.magazines==magazinesBefore);
  assert(invalid.fireCooldown==cooldownBefore);
  assert(invalid.reloadTimer==reloadBefore);
  assert(invalid.recoil==recoilBefore);
  assert(invalid.muzzleFlash==flashBefore);
  assert(invalid.lastShotHit==hitBefore);
  assert(invalid.actors.size()==actorsBefore.size());
  for(size_t i=0;i<actorsBefore.size();++i){
   const auto& a=invalid.actors[i];const auto& b=actorsBefore[i];
   assert(a.position.x==b.position.x&&a.position.y==b.position.y);
   assert(a.type==b.type&&a.health==b.health&&a.active==b.active);
   assert(a.cooldown==b.cooldown&&a.alertTimer==b.alertTimer&&a.hitReaction==b.hitReaction);
  }
 }
 // Both supported weapon slots remain usable.
 {
  auto secondary=newGame(42);selectWeapon(secondary,1);
  const int ammoBefore=secondary.ammo, reserveBefore=secondary.weaponAmmo[1], magazineBefore=secondary.magazines[1];
  assert(fire(secondary));
  assert(secondary.ammo==ammoBefore-1);
  assert(secondary.weaponAmmo[1]==reserveBefore-1);
  assert(secondary.magazines[1]==magazineBefore-1);
  assert(secondary.fireCooldown>0&&secondary.muzzleFlash>0&&secondary.recoil>0);
 }
 g.health=60;g.actors.push_back({p,ActorType::Health,1,true,0});collect(g);assert(g.health==90&&g.pickups==1);
 g.actors.push_back({p,ActorType::Ammo,1,true,0});int ammo=g.ammo;collect(g);assert(g.ammo==ammo+20&&g.pickups==2);
 // Direct door updates reject non-finite/negative elapsed time without changing portals.
 {
  auto guarded=newGame(42);assert(!guarded.doors.empty());
  const auto initialDoor=guarded.doors.front();
  const int room=initialDoor.room,wall=initialDoor.wall,other=initialDoor.otherRoom,otherWall=initialDoor.otherWall;
  const int nearBefore=guarded.world.rooms[room].walls[wall].neighbor;
  const int farBefore=guarded.world.rooms[other].walls[otherWall].neighbor;
  for(double invalidDt : {std::numeric_limits<double>::quiet_NaN(),inf,-inf,-1.}){
   updateDoors(guarded,invalidDt);
   assert(guarded.doors.front().openness==initialDoor.openness);
   assert(std::isfinite(guarded.doors.front().openness));
   assert(guarded.world.rooms[room].walls[wall].neighbor==nearBefore);
   assert(guarded.world.rooms[other].walls[otherWall].neighbor==farBefore);
  }
  // Zero elapsed time still refreshes reciprocal portal state from openness.
  guarded.doors.front().openness=.92;
  updateDoors(guarded,0.);
  assert(guarded.world.rooms[room].walls[wall].neighbor==other);
  assert(guarded.world.rooms[other].walls[otherWall].neighbor==room);
  guarded.doors.front().openness=initialDoor.openness;
  updateDoors(guarded,0.);
  assert(guarded.world.rooms[room].walls[wall].neighbor==nearBefore);
  assert(guarded.world.rooms[other].walls[otherWall].neighbor==farBefore);
  guarded.doors.front().open=true;
  updateDoors(guarded,.1);
  assert(guarded.doors.front().openness>initialDoor.openness);
  assert(std::isfinite(guarded.doors.front().openness));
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
