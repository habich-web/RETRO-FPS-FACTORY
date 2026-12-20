#include "sector_game.hpp"
#include <algorithm>
#include <cmath>
#include <random>
#include <queue>
namespace sector {
Game newGame(uint32_t seed){Game g;g.seed=seed;g.world=generate(seed);g.player=g.world.spawn;std::mt19937 rng(seed^0x7ac45e21u);
 for(size_t i=1;i<g.world.rooms.size();++i){const auto& r=g.world.rooms[i];V pos=r.center;
  if(!traversable(g.world,pos,.20,r.floorAt(pos),1.65))continue;
  if(i%7==0)g.actors.push_back({pos,ActorType::Key,1,true,0});
  else if(i%3==0)g.actors.push_back({pos,ActorType::Health,1,true,0});
  else if(i%4==0)g.actors.push_back({pos,ActorType::Ammo,1,true,0});
  else {auto kind=static_cast<EnemyKind>(rng()%3); int hp=kind==EnemyKind::Heavy?90:kind==EnemyKind::Runner?35:55;g.actors.push_back({pos,ActorType::Enemy,hp,true,0,kind});}
 }
 // Interactive mission equipment and destructible supply caches are placed in traversable rooms.
 for(size_t i=3;i<g.world.rooms.size();i+=11){V pos=g.world.rooms[i].center;if(traversable(g.world,pos,.20,g.world.rooms[i].floorAt(pos),1.65))g.actors.push_back({pos,ActorType::Switch,1,true,0});}
 for(size_t i=5;i<g.world.rooms.size();i+=9){V pos=g.world.rooms[i].center;if(traversable(g.world,pos,.20,g.world.rooms[i].floorAt(pos),1.65))g.actors.push_back({pos,ActorType::Cache,25,true,0});}
 for(size_t i=8;i<g.world.rooms.size();i+=13){V pos=g.world.rooms[i].center;if(traversable(g.world,pos,.20,g.world.rooms[i].floorAt(pos),1.65))g.actors.push_back({pos,ActorType::Barrel,30,true,0});}
 // Build doors on geometrically reciprocal portals. Every seed has several doors,
 // including an early, visible one on the main route. Keys start on the spawn side.
 // A single reusable key is placed at spawn for each locked door to guarantee progress.
 for(size_t i=1;i<g.world.rooms.size();++i){auto& r=g.world.rooms[i];for(size_t j=0;j<r.walls.size();++j){auto& wall=r.walls[j];if(wall.neighbor<0||wall.neighbor>=(int)i)continue;
  int other=wall.neighbor,mirror=-1;auto& adjacent=g.world.rooms[other];
  for(size_t k=0;k<adjacent.walls.size();++k){auto& back=adjacent.walls[k];if(back.neighbor==(int)i&&len2(back.a-wall.b)<.001&&len2(back.b-wall.a)<.001){mirror=(int)k;break;}}
  if(mirror<0)continue;
  // Place doors regularly across the spine and on some side branches.
  if((g.doors.empty() || (i+seed)%4==0) && g.doors.size()<18){
   bool locked=g.doors.size()==1 || (g.doors.size()>2 && g.doors.size()%5==0);
   g.doors.push_back({(int)i,(int)j,other,mirror,false,(wall.a+wall.b)*.5,0.0,locked});
   wall.neighbor=-1;adjacent.walls[mirror].neighbor=-1;
   if(locked)g.actors.push_back({g.world.spawn,ActorType::Key,1,true,0});
  }
 }}
 return g;}
bool objectiveSatisfied(const Game& g){
 switch(g.missionKind){
 case MissionKind::EliminateQuota:return g.kills>=g.missionTarget;
 case MissionKind::RecoverIntel:return g.intelCollected>=g.missionTarget;
 case MissionKind::ExploreSecrets:return g.secretsFound>=g.missionTarget;
 case MissionKind::ActivateSwitches:return g.switchesActivated>=g.missionTarget;
 default:for(const auto& a:g.actors)if(a.active&&a.type==ActorType::Enemy)return false;return true;
 }
}
const char* objectiveLabel(const Game& g){
 switch(g.missionKind){case MissionKind::EliminateQuota:return "ELIMINATE TARGETS THEN EXIT";
 case MissionKind::RecoverIntel:return "RECOVER INTEL THEN EXIT";
 case MissionKind::ExploreSecrets:return "FIND SECRETS THEN EXIT";
 case MissionKind::ActivateSwitches:return "ACTIVATE SWITCHES THEN EXIT";
 default:return "CLEAR ENEMIES THEN EXIT";}
}
bool structurallyConnected(const Game& g){World w=g.world;for(const auto& d:g.doors){w.rooms[d.room].walls[d.wall].neighbor=d.otherRoom;w.rooms[d.otherRoom].walls[d.otherWall].neighbor=d.room;}return connected(w);}
void selectWeapon(Game& g,int weapon){if(weapon>=0&&weapon<=1)g.weapon=weapon;}
// Door traversal is derived from animated openness, not the E-key toggle.
// Both reciprocal walls are updated together, for player, AI and raycasting.
bool doorBlocks(const Game&,const Door& d){return !std::isfinite(d.openness)||d.openness<0.92;}
void updateDoors(Game& g,double dt){
 // Direct callers must not allow NaN/Inf to poison door openness or portal links.
 // Return before touching either value so the current reciprocal state is preserved.
 if(!std::isfinite(dt))return;
 for(auto& d:g.doors){
  double next=std::clamp(d.openness+(d.open?1.:-1.)*dt*1.8,0.,1.);
  // Do not shut a moving door onto the player or a living enemy.
  if(!d.open && next<.92){bool occupied=distSeg(g.player,g.world.rooms[d.room].walls[d.wall].a,g.world.rooms[d.room].walls[d.wall].b)<.50;
   for(const auto& a:g.actors)if(a.active&&a.type==ActorType::Enemy&&distSeg(a.position,g.world.rooms[d.room].walls[d.wall].a,g.world.rooms[d.room].walls[d.wall].b)<.48)occupied=true;
   if(occupied){d.open=true;next=d.openness;}
  }
  d.openness=next;bool pass=!doorBlocks(g,d);
  g.world.rooms[d.room].walls[d.wall].neighbor=pass?d.otherRoom:-1;
  g.world.rooms[d.otherRoom].walls[d.otherWall].neighbor=pass?d.room:-1;
 }
}
std::vector<int> navigationPath(const Game& g,int start,int goal,bool includeClosedDoors){
 const int n=(int)g.world.rooms.size();if(start<0||goal<0||start>=n||goal>=n)return {};
 std::vector<int> prev(n,-1);std::queue<int> q;q.push(start);prev[start]=start;
 while(!q.empty()){int room=q.front();q.pop();if(room==goal)break;
  for(size_t wi=0;wi<g.world.rooms[room].walls.size();++wi){
   const auto& wall=g.world.rooms[room].walls[wi];int next=wall.neighbor;
   if(next<0&&includeClosedDoors){for(const auto& d:g.doors)if(d.room==room&&d.wall==(int)wi){next=d.otherRoom;break;}else if(d.otherRoom==room&&d.otherWall==(int)wi){next=d.room;break;}}
   if(next<0||next>=n||prev[next]>=0)continue;
   V midpoint=(wall.a+wall.b)*.5;const auto& other=g.world.rooms[next];
   double lower=std::max(g.world.rooms[room].floorAt(midpoint),other.floorAt(midpoint));
   if(std::min(g.world.rooms[room].ceil,other.ceil)-lower<1.65)continue;
   prev[next]=room;q.push(next);
  }
 }
 if(prev[goal]<0)return {};std::vector<int> path;for(int at=goal;at!=start;at=prev[at])path.push_back(at);path.push_back(start);std::reverse(path.begin(),path.end());return path;
}
bool interact(Game& g,double reach){
 int chosen=-1;double best=reach*reach;V forward{std::cos(g.yaw),std::sin(g.yaw)};
 for(size_t i=0;i<g.actors.size();++i){const auto& a=g.actors[i];if(!a.active||a.type!=ActorType::Switch)continue;
 V d=a.position-g.player;double ds=len2(d);if(ds<best&&dot(d,forward)>0){best=ds;chosen=(int)i;}}
 if(chosen<0)return false;g.actors[chosen].active=false;++g.switchesActivated;++g.pickups;return true;
}
bool useDoor(Game& g,double reach){if(!std::isfinite(reach)||reach<=0.)return false;int chosen=-1;double best=reach*reach;V forward{std::cos(g.yaw),std::sin(g.yaw)};
 for(size_t i=0;i<g.doors.size();++i){V d=g.doors[i].center-g.player;double dist=len2(d);if(dist<best&&dot(d,forward)>0){best=dist;chosen=(int)i;}}
 if(chosen<0)return false;auto& d=g.doors[chosen];if(d.locked){if(g.keys==0)return false;--g.keys;d.locked=false;}d.open=!d.open;return true;}
V movePlayer(Game& g,V delta,double radius){int room=locate(g.world,g.player);double feet=room>=0?g.world.rooms[room].floorAt(g.player):0;return moveSlide(g.world,g.player,delta,radius,feet,1.65);}
void collect(Game& g){for(auto& a:g.actors){if(!a.active||a.type==ActorType::Enemy||a.type==ActorType::Switch||a.type==ActorType::Cache||len2(a.position-g.player)>.7*.7)continue;
 if(a.type==ActorType::Health){if(g.health>=100)continue;g.health=std::min(100,g.health+30);}else if(a.type==ActorType::Key){++g.keys;if(g.missionKind==MissionKind::RecoverIntel)++g.intelCollected;}else {g.ammo+=20;g.weaponAmmo[0]+=15;g.weaponAmmo[1]+=5;}
 a.active=false;++g.pickups;}}
void tick(Game& g,double dt){
 if(!std::isfinite(dt))dt=0.;
 dt=std::clamp(dt,0.,.05);g.recoil=std::max(0.,g.recoil-dt*3.);g.muzzleFlash=std::max(0.,g.muzzleFlash-dt);g.damageFlash=std::max(0.,g.damageFlash-dt);g.impactFlash=std::max(0.,g.impactFlash-dt);g.reloadTimer=std::max(0.,g.reloadTimer-dt);g.worldTime+=dt;updateDoors(g,dt);g.fireCooldown=std::max(0.,g.fireCooldown-dt);
 for(auto& a:g.actors){if(!a.active||a.type!=ActorType::Enemy)continue;a.animation+=dt*(a.kind==EnemyKind::Runner?8.:a.kind==EnemyKind::Heavy?3.:5.);a.alertTimer=std::max(0.,a.alertTimer-dt);a.cooldown=std::max(0.,a.cooldown-dt);a.patrolPhase+=dt;a.hitReaction=std::max(0.,a.hitReaction-dt);
 V d=g.player-a.position;double distance=std::sqrt(len2(d));if(distance<.001)continue;
 // Distant enemies patrol their own room instead of freezing in place.
 if(distance>34&&a.alertTimer<=0){a.aiState=AIState::Patrol;int own=locate(g.world,a.position);if(own>=0){V dest=g.world.rooms[own].center+V{std::cos(a.patrolPhase*.6+double(own))*.7,std::sin(a.patrolPhase*.6+double(own))*.7};V delta=dest-a.position;double d2=len2(delta);if(d2>.5){double speed=.35*dt/std::sqrt(d2);a.position=moveSlide(g.world,a.position,delta*speed,.22,g.world.rooms[own].floorAt(a.position),1.65);}}continue;}
 int room=locate(g.world,a.position),playerRoom=locate(g.world,g.player);if(room<0||playerRoom<0)continue;
 double eye=g.world.rooms[room].floorAt(a.position)+1.2;
 auto hit=trace(g.world,a.position,d*(1./distance),distance,eye,room);
 bool visible=(!hit.hit||hit.distance>=distance-.2);
 if(visible){a.aiState=distance<1.6?AIState::Attack:(a.health<20?AIState::Retreat:AIState::Chase);a.lastKnownPlayer=g.player;a.investigateTimer=5.;a.alertTimer=std::max(a.alertTimer,5.);}
 else {a.investigateTimer=std::max(0.,a.investigateTimer-dt);a.aiState=a.investigateTimer>0?AIState::Investigate:AIState::Search;}
 V target=g.player;if(a.aiState==AIState::Retreat){V away=a.position-g.player;double l=std::sqrt(len2(away));if(l>.001)target=a.position+away*(2./l);}
 if(!visible){
  a.alertTimer=std::max(a.alertTimer,3.0);
  // Shared portal graph guides pursuit around bends; doors block navigation until opened.
  auto path=navigationPath(g,room,playerRoom,false);
  if(path.size()<2){
   // An alerted enemy can open an unlocked door blocking the route.
   auto blocked=navigationPath(g,room,playerRoom,true);
   if(blocked.size()>1){for(auto& door:g.doors){if(door.locked||door.open)continue;
    if((door.room==room&&door.otherRoom==blocked[1])||(door.otherRoom==room&&door.room==blocked[1])){
     if(len2(door.center-a.position)<2.0*2.0){door.open=true;break;}
    }
   }}continue;
  }
  int next=path[1];bool found=false;
  for(const auto& wall:g.world.rooms[room].walls)if(wall.neighbor==next){target=(wall.a+wall.b)*.5;found=true;break;}
  if(!found)continue;
  if(a.investigateTimer>0&&room==playerRoom)target=a.lastKnownPlayer;
 }
 V step=target-a.position;double stepLength=std::sqrt(len2(step));
 if((!visible||distance>1.35||a.aiState==AIState::Retreat)&&stepLength>.12){double speed=a.kind==EnemyKind::Runner?2.2:a.kind==EnemyKind::Heavy?.85:1.35;speed*=g.factoryEnemySpeedPercent[int(a.kind)]/100.;
  V move=step*(std::min(dt*speed,stepLength)/stepLength);
  a.position=moveSlide(g.world,a.position,move,.22,g.world.rooms[room].floorAt(a.position),1.65);
 }else if(visible&&a.cooldown<=0){g.health=std::max(0,g.health-(a.kind==EnemyKind::Heavy?14:a.kind==EnemyKind::Runner?5:8));g.damageFlash=.24;a.cooldown=a.kind==EnemyKind::Runner?.65:a.kind==EnemyKind::Heavy?1.6:1.1;}

 }collect(g);int playerRoom=locate(g.world,g.player);if(playerRoom>=0&&g.world.rooms[playerRoom].kind==90&&std::find(g.discoveredSecrets.begin(),g.discoveredSecrets.end(),playerRoom)==g.discoveredSecrets.end()){g.discoveredSecrets.push_back(playerRoom);++g.secretsFound;g.ammo+=10;}if(g.health>0&&len2(g.player-g.world.goal)<1.1*1.1&&objectiveSatisfied(g))g.completed=true;}
bool reload(Game& g){if(g.reloadTimer>0||g.magazines[g.weapon]>=g.magazineCapacity[g.weapon]||g.weaponAmmo[g.weapon]<=g.magazines[g.weapon])return false;int amount=std::min(g.magazineCapacity[g.weapon]-g.magazines[g.weapon],g.weaponAmmo[g.weapon]-g.magazines[g.weapon]);g.magazines[g.weapon]+=amount;g.reloadTimer=g.weapon==0?.85:1.35;return true;}
bool fire(Game& g){g.lastShotHit=false;if(g.magazines[g.weapon]==0 && g.reloadTimer<=0){reload(g);return false;}if(g.ammo<=0||g.weaponAmmo[g.weapon]<=0||g.magazines[g.weapon]<=0||g.reloadTimer>0||g.fireCooldown>0||g.health<=0)return false;--g.ammo;--g.weaponAmmo[g.weapon];--g.magazines[g.weapon];g.muzzleFlash=.13;g.fireCooldown=g.factoryWeaponCooldownMs[g.weapon]/1000.;g.recoil=std::min(1.,g.recoil+(g.weapon==0?.12:.38));
 V dir{std::cos(g.yaw),std::sin(g.yaw)};int room=locate(g.world,g.player);if(room<0)return true;
 double z=g.world.rooms[room].floorAt(g.player)+1.62;
 auto wall=trace(g.world,g.player,dir,35,z,room);double nearest=wall.hit?wall.distance:35.;int target=-1;
 for(size_t i=0;i<g.actors.size();++i){const auto& a=g.actors[i];if(!a.active||(a.type!=ActorType::Enemy&&a.type!=ActorType::Cache&&a.type!=ActorType::Barrel))continue;
 V d=a.position-g.player;double along=dot(d,dir);if(along<.15||along>=nearest)continue;
 double lateral=std::abs(cross(dir,d));if(lateral>(g.weapon==0?.27:.62))continue;
 // Verify no opaque wall obstructs this target.
 auto occlusion=trace(g.world,g.player,dir,along,z,room);if(occlusion.hit&&occlusion.distance<along-.15)continue;
 nearest=along;target=(int)i;
 }
 if(target>=0){g.lastShotHit=true;g.impactFlash=.16;auto& a=g.actors[target];a.hitReaction=.22;a.health-=g.factoryWeaponDamage[g.weapon];a.alertTimer=6.0;if(a.health<=0){a.active=false;if(a.type==ActorType::Barrel){++g.barrelsExploded;g.impactFlash=.4;for(auto& victim:g.actors)if(victim.active&&victim.type==ActorType::Enemy&&len2(victim.position-a.position)<3.5*3.5){victim.health-=55;victim.hitReaction=.4;if(victim.health<=0){victim.active=false;++g.kills;}}if(len2(g.player-a.position)<3.5*3.5){g.health=std::max(0,g.health-25);g.damageFlash=.4;}}else if(a.type==ActorType::Cache){++g.cachesDestroyed;g.ammo+=12;g.weaponAmmo[0]+=8;g.weaponAmmo[1]+=4;}else ++g.kills;}}return true;}
}
