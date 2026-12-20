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
 // Invalid weapon indices must fail before touching any gameplay state or indexing arrays.
 for(int invalidWeapon : {-1,2}){
  auto invalid=newGame(900+static_cast<unsigned>(invalidWeapon+2));
  invalid.weapon=invalidWeapon;invalid.lastShotHit=true;invalid.fireCooldown=.37;invalid.reloadTimer=.21;
  invalid.recoil=.63;invalid.muzzleFlash=.09;invalid.ammo=41;invalid.weaponAmmo={{31,17}};invalid.magazines={{7,4}};
  invalid.actors.clear();invalid.actors.push_back({{2.5,3.5},ActorType::Enemy,47,true,.42});
  const int ammoBefore=invalid.ammo;const auto weaponAmmoBefore=invalid.weaponAmmo;
  const auto magazinesBefore=invalid.magazines;const double cooldownBefore=invalid.fireCooldown;
  const double reloadBefore=invalid.reloadTimer;const double recoilBefore=invalid.recoil;
  const double flashBefore=invalid.muzzleFlash;const bool hitBefore=invalid.lastShotHit;
  const auto actorsBefore=invalid.actors;
  assert(!fire(invalid));
  assert(invalid.ammo==ammoBefore&&invalid.weaponAmmo==weaponAmmoBefore&&invalid.magazines==magazinesBefore);
  assert(invalid.fireCooldown==cooldownBefore&&invalid.reloadTimer==reloadBefore&&invalid.recoil==recoilBefore);
  assert(invalid.muzzleFlash==flashBefore&&invalid.lastShotHit==hitBefore);
  assert(invalid.actors.size()==actorsBefore.size());
  for(size_t i=0;i<invalid.actors.size();++i){
   const auto& a=invalid.actors[i];const auto& before=actorsBefore[i];
   assert(a.position.x==before.position.x&&a.position.y==before.position.y);
   assert(a.type==before.type&&a.health==before.health&&a.active==before.active);
   assert(a.cooldown==before.cooldown&&a.hitReaction==before.hitReaction&&a.alertTimer==before.alertTimer);
  }
 }
 // Both supported weapon slots remain usable.
 {auto valid=newGame(901);valid.actors.clear();valid.weapon=0;const int ammo0=valid.ammo;
  assert(fire(valid));assert(valid.ammo==ammo0-1);assert(valid.magazines[0]==11);}
 {auto valid=newGame(902);valid.actors.clear();valid.weapon=1;const int ammo1=valid.ammo;
  assert(fire(valid));assert(valid.ammo==ammo1-1);assert(valid.magazines[1]==5);}
 // Invalid weapon indices must fail closed without mutating combat state.
 for(int invalidWeapon : {-1,2}){
  auto invalid=newGame(42);invalid.weapon=invalidWeapon;invalid.lastShotHit=true;
  const auto ammoBefore=invalid.ammo, weaponAmmoBefore=invalid.weaponAmmo, magazinesBefore=invalid.magazines;
  const auto cooldownBefore=invalid.fireCooldown,reloadBefore=invalid.reloadTimer;
  const auto recoilBefore=invalid.recoil,flashBefore=invalid.muzzleFlash,impactBefore=invalid.impactFlash;
  const auto healthBefore=invalid.health,killsBefore=invalid.kills;
  const auto actorCount=invalid.actors.size();
  assert(!fire(invalid));
  assert(invalid.ammo==ammoBefore&&invalid.weaponAmmo==weaponAmmoBefore&&invalid.magazines==magazinesBefore);
  assert(invalid.fireCooldown==cooldownBefore&&invalid.reloadTimer==reloadBefore);
  assert(invalid.recoil==recoilBefore&&invalid.muzzleFlash==flashBefore&&invalid.impactFlash==impactBefore);
  assert(invalid.health==healthBefore&&invalid.kills==killsBefore&&invalid.actors.size()==actorCount);
  assert(invalid.lastShotHit);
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
