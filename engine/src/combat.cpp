#include "combat.hpp"
#include <cmath>
#include <algorithm>
#include <vector>
#include <utility>
#include <limits>
// Match path traversal to the enemy collision radius, including tight corners.
static bool enemyCellClear(const World& w,int x,int y){
 constexpr double radius=0.19;
 const double cx=x+0.5,cy=y+0.5;
 return w.canOccupy(cx,cy,radius);
}
// Bounded grid routing shared by tactical target validation and movement.
static std::vector<int> routeCells(const World& w,int sx,int sy,int tx,int ty){
 const int width=w.width(),height=w.height();
 if(width<=0||height<=0||width>256||height>256||sx<0||sy<0||tx<0||ty<0||sx>=width||tx>=width||sy>=height||ty>=height||!enemyCellClear(w,sx,sy)||!enemyCellClear(w,tx,ty))return {};
 std::vector<int> previous((size_t)width*height,-1);
 std::vector<int> pending; pending.reserve((size_t)width*height); size_t head=0;
 std::vector<unsigned char> clearance((size_t)width*height,0); // 0 unknown, 1 blocked, 2 clear
 const int start=sy*width+sx,goal=ty*width+tx;previous[start]=start;pending.push_back(start);clearance[start]=2;
 constexpr int ox[4]={1,0,-1,0},oy[4]={0,1,0,-1};
 while(head<pending.size()&&previous[goal]<0){
  int cell=pending[head++];int cx=cell%width,cy=cell/width;
  for(int k=0;k<4;++k){int nx=cx+ox[k],ny=cy+oy[k];
   if(nx<0||ny<0||nx>=width||ny>=height)continue;
   int next=ny*width+nx;if(previous[next]>=0||clearance[next]==1)continue;
   if(clearance[next]==0)clearance[next]=enemyCellClear(w,nx,ny)?2:1;
   if(clearance[next]!=2)continue;
   previous[next]=cell;pending.push_back(next);
  }
 }
 if(previous[goal]<0)return {};
 std::vector<int> path;for(int cell=goal;cell!=start;cell=previous[cell])path.push_back(cell);
 std::reverse(path.begin(),path.end());return path;
}
Combat Combat::populate(const World& w,const Player& p,const GameProfile& profile){
 Combat c;c.profile=profile;
 // Encounter styles are consumed by the runtime and influence real placements.
 // Stable integer hashing makes the same level and profile reproducible.
 const int width=w.width(),height=w.height();
 for(int y=1;y<height-1;++y)for(int x=1;x<width-1;++x){
  if(w.solid(x,y))continue;
  const double distance=std::hypot(x+.5-p.x,y+.5-p.y);
  if(distance<2.5)continue;
  int neighbors=0;
  for(const auto& [dx,dy]:{std::pair{-1,0},std::pair{1,0},std::pair{0,-1},std::pair{0,1}})
   if(!w.solid(x+dx,y+dy))++neighbors;
  const unsigned hash=static_cast<unsigned>(x*73856093u)^static_cast<unsigned>(y*19349663u);
  bool spawn=false;
  if(profile.encounterStyle=="ambush"){
   // Prefer junctions and corners; fewer enemies in long open corridors.
   spawn=(neighbors>=3 && hash%static_cast<unsigned>(std::max(4,profile.enemyDensity/2))==0);
  }else if(profile.encounterStyle=="patrol"){
   // Spread individual patrols through walkable corridors.
   spawn=(neighbors==2 && hash%static_cast<unsigned>(profile.enemyDensity)==0);
  }else if(profile.encounterStyle=="siege"){
   // Concentrate defenders farther from the player's start.
   spawn=(distance>std::max(width,height)*.35 && hash%static_cast<unsigned>(std::max(4,profile.enemyDensity/2))==0);
  }else{
   // Classic dispersed skirmishes.
   spawn=((x*31+y*17)%profile.enemyDensity==0);
  }
  // Avoid overlapping encounter spawns, improving early squad navigation.
  if(spawn){
   bool crowded=false;
   for(const auto& other:c.enemies){
    if(std::hypot(other.x-(x+.5),other.y-(y+.5))<1.7){crowded=true;break;}
   }
   if(!crowded)c.enemies.push_back({x+.5,y+.5,profile.enemyHp});
  }
 }
 // All valid maps must still contain a combatant for eliminate objectives.
 if(c.enemies.empty())for(int y=1;y<height-1&&c.enemies.empty();++y)
  for(int x=1;x<width-1;++x)
   if(!w.solid(x,y)&&std::hypot(x+.5-p.x,y+.5-p.y)>2.5){c.enemies.push_back({x+.5,y+.5,profile.enemyHp});break;}
 // Stable squad roles: assault, left flank, right flank, cover fire.
 for(size_t i=0;i<c.enemies.size();++i){
  auto& e=c.enemies[i]; e.tacticalRole=static_cast<int>(i%4);
  e.squadId=static_cast<int>(i/4);
  e.strafeDirection=(e.tacticalRole==1)?-1:1;
  e.rangedCooldown+=static_cast<double>(i%4)*0.33;
 }
 // v0.9.30: deterministic roster archetypes: resilient bruisers, agile
 // skirmishers and mixed guards. All remain compatible with existing AI.
 for(size_t i=0;i<c.enemies.size();++i){
  auto& e=c.enemies[i];
  if(profile.enemyRoster=="bruisers" || (profile.enemyRoster=="balanced" && i%5==0))
   e.hp+=2;
  else if(profile.enemyRoster=="guards" && i%3==0)
   e.hp+=1;
  if(profile.missionModifier=="hard_target" && i%4==0)e.hp+=2;
 }
 // Pickups are deterministically positioned in traversable tiles, away from spawn.
 for(int y=1;y<w.height()-1;++y)for(int x=1;x<w.width()-1;++x){
  if(!w.solid(x,y)&&std::hypot(x+.5-p.x,y+.5-p.y)>2.0&&(x*19+y*23)%profile.pickupDensity==0)
   c.pickups.push_back({x+.5,y+.5,((x+y)%2)==0,true});
 }
 // Guaranteed third-weapon pickup: choose a reachable, non-spawn floor tile.
 // Placement is deterministic for each generated map and requires no profile changes.
 {
  const int sx=(int)std::floor(p.x),sy=(int)std::floor(p.y);
  std::vector<int> seen((size_t)width*height,0), reachable;
  if(sx>=0&&sy>=0&&sx<width&&sy<height&&!w.solid(sx,sy)){
   const int start=sy*width+sx;seen[start]=1;reachable.push_back(start);
  }
  for(size_t i=0;i<reachable.size();++i){
   const int cell=reachable[i],x=cell%width,y=cell/width;
   for(const auto& [dx,dy]:{std::pair{-1,0},std::pair{1,0},std::pair{0,-1},std::pair{0,1}}){
    const int nx=x+dx,ny=y+dy;
    if(nx<0||ny<0||nx>=width||ny>=height||w.solid(nx,ny))continue;
    const int next=ny*width+nx;
    if(!seen[next]){seen[next]=1;reachable.push_back(next);}
   }
  }
  if(!reachable.empty()){
   // Place around the middle of the reachable traversal, avoiding the spawn.
   const int cell=reachable[reachable.size()/2];
   c.pickups.push_back({cell%width+.5,cell/width+.5,false,true,false,true});
  }
 }
 // Recover missions use collectible intel caches, with three guaranteed reachable
 // locations from the player's connected component when available.
 if(profile.objective=="recover"){
  const auto startX=(int)std::floor(p.x),startY=(int)std::floor(p.y);
  std::vector<int> seen((size_t)width*height,0),queue;
  if(startX>=0&&startY>=0&&startX<width&&startY<height&&!w.solid(startX,startY)){
   int start=startY*width+startX;seen[start]=1;queue.push_back(start);
  }
  for(size_t i=0;i<queue.size();++i){
   int cell=queue[i],x=cell%width,y=cell/width;
   for(const auto& [dx,dy]:{std::pair{-1,0},std::pair{1,0},std::pair{0,-1},std::pair{0,1}}){
    int nx=x+dx,ny=y+dy;
    if(nx<0||ny<0||nx>=width||ny>=height||w.solid(nx,ny))continue;
    int n=ny*width+nx;if(!seen[n]){seen[n]=1;queue.push_back(n);}
   }
  }
  // Spread intel through reachable rooms, never inside walls or behind doors.
  std::vector<int> eligible;
  for(int cell:queue){int x=cell%width,y=cell/width;
   if(std::hypot(x+.5-p.x,y+.5-p.y)>1.8)eligible.push_back(cell);
  }
  for(int k=0;k<3 && !eligible.empty();++k){
   const size_t index=(eligible.size()-1)*(size_t)(k+1)/3;
   int cell=eligible[index];
   c.pickups.push_back({cell%width+.5,cell/width+.5,false,true,true});
  }
  // Tiny maps remain completable: allow immediate caches at the player spawn.
  while(std::count_if(c.pickups.begin(),c.pickups.end(),[](const Pickup& item){return item.intel;})<3)
   c.pickups.push_back({p.x,p.y,false,true,true});
 }
 return c;
}
bool Combat::objectiveComplete() const {
 if(profile.objective=="survive")return elapsed>=profile.surviveSeconds && playerHealth>0;
 if(profile.objective=="recover")return intelCollected>=3 && playerHealth>0;
 if(profile.objective=="purge")return kills>=std::max(1,(int(enemies.size())*3+3)/4);
 return !enemies.empty() && kills==(int)enemies.size();
}
bool Combat::fire(const World& w,const Player& p){
 if(weapon==2){if(ammo<=0)return false;--ammo;}
 if(weapon==3){if(!precisionUnlocked||precisionAmmo<=0)return false;--precisionAmmo;}
 weaponFlash=0.095;weaponKick=0.18;
 bool hit=shoot(w,p);
 // The kinetic configuration gives the repeater a second closely spaced hit ray.
 if(profile.weaponStyle=="kinetic" && weapon==2)hit=shoot(w,p)||hit;
 if(hit)hitFlash=0.14;
 return hit;
}
bool Combat::shoot(const World& w,const Player& p){
 ++shots;
 int target=-1;double nearest=1e9;
 const double dx=std::cos(p.yaw),dy=std::sin(p.yaw);
 for(size_t i=0;i<enemies.size();++i){
  const auto &e=enemies[i];if(e.hp<=0)continue;
  const double vx=e.x-p.x,vy=e.y-p.y;
  const double distance=vx*dx+vy*dy;
  if(distance<=0||distance>24)continue;
  const double lateral=std::abs(vx*dy-vy*dx);
  if(lateral>.30)continue;
  // Eye height 0.5, enemy spans height 0.05 to 0.90.
  const double hitHeight=.5+distance*std::tan(p.pitch);
  if(hitHeight<.05||hitHeight>.90)continue;
  bool blocked=false;
  blocked=!w.clearSegment(p.x,p.y,p.x+dx*distance,p.y+dy*distance);
  if(!blocked&&distance<nearest){nearest=distance;target=(int)i;}
 }
 if(target<0)return false;
 ++hits;int damage=weapon==3?3:((profile.weaponStyle=="plasma" || (profile.weaponStyle=="precision" && weapon==1))?2:1);
 enemies[target].hp=std::max(0,enemies[target].hp-damage);
 enemies[target].stagger=weapon==3?0.38:(weapon==2?0.12:0.22);
 enemies[target].suppression=std::min(1.0,enemies[target].suppression+(weapon==3?0.55:weapon==2?0.20:0.32));
 enemies[target].awareness=Awareness::Alert; enemies[target].awarenessTimer=6.0; enemies[target].lastKnownX=p.x; enemies[target].lastKnownY=p.y;
 // Under fire, living ranged enemies briefly evade perpendicular to the shooter.
 if(enemies[target].hp>0){enemies[target].dodgeTimer=.75; enemies[target].strafeDirection=((target&1)==0)?1:-1;}
 if(enemies[target].hp==0){++kills;enemies[target].windup=0;enemies[target].deathTime=0;}
 return true;
}

// Deterministic pursuit: enemies cannot see through walls or walk through solid cells.
void Combat::update(const World& w,const Player& p,double dt){
 dt=std::clamp(dt,0.0,0.05);
 elapsed+=dt;
 damageFlash=std::max(0.0,damageFlash-dt);
 weaponFlash=std::max(0.0,weaponFlash-dt);
 weaponKick=std::max(0.0,weaponKick-dt*1.6);
 hitFlash=std::max(0.0,hitFlash-dt);
 for(auto& e:enemies)if(e.hp<=0)e.deathTime=std::min(1.0,e.deathTime+dt);
 for(auto& item:pickups)if(item.active&&std::hypot(item.x-p.x,item.y-p.y)<0.55){
  // Nearby supplies still require a clear path through the level geometry.
  if(!w.clearSegment(p.x,p.y,item.x,item.y))continue;
  if(item.precision){
   // Preserve spare supplies when full, but always allow the initial unlock.
   if(precisionUnlocked&&precisionAmmo>=maxPrecisionAmmo)continue;
   precisionUnlocked=true;precisionAmmo=std::min(maxPrecisionAmmo,precisionAmmo+12);weapon=3;
  }
  else if(item.intel){++intelCollected;}
  else if(item.health){if(playerHealth>=100)continue;playerHealth=std::min(100,playerHealth+25);}
  else {if(ammo>=maxAmmo)continue;ammo=std::min(maxAmmo,ammo+20);}
  item.active=false;++pickupsCollected;
 }
 for(auto& b:projectiles){
  if(b.life<=0)continue;
  double travel=dt*3.2;const int steps=std::max(1,(int)std::ceil(travel/.08));
  for(int i=0;i<steps&&b.life>0;++i){
   const double oldX=b.x,oldY=b.y;
   b.x+=b.vx*travel/steps;b.y+=b.vy*travel/steps;
   if(!w.clearSegment(oldX,oldY,b.x,b.y)){b.life=0;break;}
   if(std::hypot(b.x-p.x,b.y-p.y)<.32){
    playerHealth=std::max(0,playerHealth-profile.rangedDamage);damageFlash=.28;++attacksLanded;b.life=0;break;
   }
  }
  b.life-=dt;
 }
 projectiles.erase(std::remove_if(projectiles.begin(),projectiles.end(),[](const Projectile& b){return b.life<=0;}),projectiles.end());
 for(auto& e:enemies){
  if(e.hp<=0)continue;
  e.awarenessTimer=std::max(0.0,e.awarenessTimer-dt);
  e.retreatTimer=std::max(0.0,e.retreatTimer-dt);
  e.suppression=std::max(0.0,e.suppression-dt*0.55);
  e.squadReportCooldown=std::max(0.0,e.squadReportCooldown-dt);
  e.flankCommitment=std::max(0.0,e.flankCommitment-dt);
  e.roleReassignmentTimer=std::max(0.0,e.roleReassignmentTimer-dt);
  e.retreatNavigationTimer=std::max(0.0,e.retreatNavigationTimer-dt);
  e.phase+=dt;
  // Evaluate movement only when a movement command was issued last frame.
  // Idle or stationary cover units must not continuously invalidate routes.
  if(e.moveRequested){
   const double progress=std::hypot(e.x-e.lastMoveX,e.y-e.lastMoveY);
   e.stuckSeconds=(progress<0.012)?std::min(2.0,e.stuckSeconds+dt):0.0;
   if(e.stuckSeconds>0.55){
    e.retreatNavigationTimer=0;e.navigationTimer=0;
    e.tacticalNavigationTimer=0;e.tacticTimer=0;
    e.stuckSeconds=0;
    e.navigationFailures=std::min(8,e.navigationFailures+1);
   }
  }else e.stuckSeconds=0;
  e.moveRequested=false;
  e.navigationRecovery=std::max(0.0,e.navigationRecovery-dt);
  e.yieldTimer=std::max(0.0,e.yieldTimer-dt);
  e.tacticTimer=std::max(0.0,e.tacticTimer-dt);
  e.stagger=std::max(0.0,e.stagger-dt);
  e.navigationTimer=std::max(0.0,e.navigationTimer-dt);
  e.tacticalNavigationTimer=std::max(0.0,e.tacticalNavigationTimer-dt);
  e.dodgeTimer=std::max(0.0,e.dodgeTimer-dt);
  e.attackCooldown=std::max(0.0,e.attackCooldown-dt);
  e.rangedCooldown=std::max(0.0,e.rangedCooldown-dt);
  // Telegraph ranged fire before releasing a projectile. Interrupt on stagger.
  if(e.stagger>0)e.windup=0;

  const double dx=p.x-e.x,dy=p.y-e.y,dist=std::hypot(dx,dy);
  if(dist<0.0001)continue;
  bool visible=true;
  for(double d=0.15;d<dist;d+=0.12){
   if(!w.clearSegment(e.x,e.y,e.x+dx*d/dist,e.y+dy*d/dist)){visible=false;break;}
  }
  // Incoming player gunfire suppresses nearby enemies without requiring a hit.
  // Only the shot event (weaponFlash) adds pressure; pressure decays over time.
  if(weaponFlash>0 && dist<7.0 && visible){
   e.suppression=std::min(1.0,e.suppression+dt*1.6);
  }
  // Sight, recent gunfire and squad reports drive bounded awareness memory.
  // Hearing is attenuated by distance and obstructing walls.
  int soundWalls=0;
  if(weaponFlash>0 && dist<12.0){
   for(double d=.3;d<dist;d+=.35)if(!w.clearSegment(e.x,e.y,e.x+dx*d/dist,e.y+dy*d/dist))++soundWalls;
  }
  const bool heardShot=weaponFlash>0 && dist+soundWalls*2.5<11.0;
  const bool spotted=visible && dist<=9.0;
  if(spotted){e.awareness=Awareness::Alert;e.awarenessTimer=5.0;e.lastKnownX=p.x;e.lastKnownY=p.y;}
  else if(heardShot && e.awareness!=Awareness::Alert && e.awareness!=Awareness::Retreating){e.awareness=Awareness::Investigating;e.awarenessTimer=3.5;e.lastKnownX=p.x;e.lastKnownY=p.y;}
  else if(e.awarenessTimer<=0){e.awareness=Awareness::Idle;}
  // Local squad reports: a sighting can alert nearby allies, but reports
  // propagate only one hop from a direct observer and have a short cooldown.
  if(e.awareness!=Awareness::Alert && e.squadReportCooldown<=0){
   for(const auto& ally:enemies){
    if(&ally==&e || ally.hp<=0 || ally.awareness!=Awareness::Alert)continue;
    if(std::hypot(ally.x-e.x,ally.y-e.y)>5.0)continue;
    if(std::hypot(ally.lastKnownX-ally.x,ally.lastKnownY-ally.y)>10.0)continue;
    e.awareness=Awareness::Investigating;
    e.awarenessTimer=std::max(e.awarenessTimer,2.5);
    e.lastKnownX=ally.lastKnownX;e.lastKnownY=ally.lastKnownY;
    e.squadReportCooldown=1.5;
    break;
   }
  }
  if(e.awareness==Awareness::Retreating && e.retreatTimer<=0){e.awareness=spotted?Awareness::Alert:Awareness::Investigating;e.awarenessTimer=std::max(e.awarenessTimer,1.5);}
  if(((e.hp<=1 && dist<4.5) || (e.suppression>0.85 && e.hp<=2 && dist<3.5)) && e.awareness==Awareness::Alert){e.awareness=Awareness::Retreating;e.retreatTimer=1.5;e.retreatNavigationTimer=0;}
  if(e.awareness==Awareness::Idle)continue;
  const bool retreating=e.awareness==Awareness::Retreating && e.retreatTimer>0;
  const double goalX=spotted?p.x:e.lastKnownX,goalY=spotted?p.y:e.lastKnownY;
  if(!spotted && std::hypot(goalX-e.x,goalY-e.y)<.4){e.awarenessTimer=0;continue;}
  // When sight is blocked, use a bounded four-neighbour tile search to pursue
  // the player around corners. Recalculate at most every 0.4 seconds per enemy.
  double targetX=goalX,targetY=goalY;
  if(!visible){
   if(e.navigationTimer<=0 || std::hypot(e.waypointX-e.x,e.waypointY-e.y)<.17){
    e.navigationTimer=.4;
    const int sx=(int)std::floor(e.x),sy=(int)std::floor(e.y);
    const auto path=routeCells(w,sx,sy,(int)std::floor(targetX),(int)std::floor(targetY));
    e.waypointX=e.x;e.waypointY=e.y;
    if(!path.empty()){e.waypointX=path.front()%w.width()+.5;e.waypointY=path.front()/w.width()+.5;}
    else e.navigationTimer=.2;
   }
   targetX=e.waypointX;targetY=e.waypointY;
   if(std::hypot(targetX-e.x,targetY-e.y)<.12)continue;
  }
  if(e.stagger>0)continue;
  if(retreating){
   // Cache a reachable escape waypoint, rather than searching 49 routes per frame.
   if(e.retreatNavigationTimer<=0 || std::hypot(e.retreatX-e.x,e.retreatY-e.y)<.25){
    const int sx=(int)std::floor(e.x),sy=(int)std::floor(e.y);
    double best=-1e9;int bestX=sx,bestY=sy;
    // One bounded BFS replaces repeated route searches for every candidate.
    const int gw=w.width(),gh=w.height();
    std::vector<int> distance((size_t)gw*gh,-1),previous((size_t)gw*gh,-1),frontier;
    if(sx>=0&&sy>=0&&sx<gw&&sy<gh&&enemyCellClear(w,sx,sy)){
     const int origin=sy*gw+sx;distance[origin]=0;previous[origin]=origin;frontier.push_back(origin);
     constexpr int offsetsX[4]={1,-1,0,0},offsetsY[4]={0,0,1,-1};
     for(size_t head=0;head<frontier.size();++head){
      const int cell=frontier[head],cx=cell%gw,cy=cell/gw;
      if(distance[cell]>=6)continue;
      for(int k=0;k<4;++k){const int nx=cx+offsetsX[k],ny=cy+offsetsY[k];
       if(nx<0||ny<0||nx>=gw||ny>=gh)continue;
       const int next=ny*gw+nx;
       if(distance[next]>=0||!enemyCellClear(w,nx,ny))continue;
       distance[next]=distance[cell]+1;previous[next]=cell;frontier.push_back(next);
      }
     }
    }
    for(int oy=-3;oy<=3;++oy)for(int ox=-3;ox<=3;++ox){
     const int tx=sx+ox,ty=sy+oy;
     if(tx<0||ty<0||tx>=gw||ty>=gh)continue;
     const int pathLength=distance[ty*gw+tx];if(pathLength<=0)continue;
     const double separation=std::hypot(tx+.5-p.x,ty+.5-p.y);
     double crowd=0;
     for(const auto& ally:enemies)if(&ally!=&e&&ally.hp>0&&std::hypot(ally.x-(tx+.5),ally.y-(ty+.5))<1.25)crowd+=2.0;
     const double score=separation-.35*pathLength-crowd;
     if(score>best){best=score;bestX=tx;bestY=ty;}
    }
    int first=bestY*gw+bestX;
    if(first>=0&&first<(int)previous.size()&&previous[first]>=0){
     const int origin=sy*gw+sx;
     while(previous[first]!=origin&&previous[first]!=first&&previous[first]>=0)first=previous[first];
     e.retreatX=first%gw+.5;e.retreatY=first/gw+.5;
    }else{e.retreatX=e.x;e.retreatY=e.y;}
    e.retreatNavigationTimer=.45;
   }
   targetX=e.retreatX;targetY=e.retreatY;
  }
  // Squad-level shared objective: nearby members of the same four-unit team
  // converge on the most recent confirmed player location. Keep reports local
  // and never use information from unrelated squads.
  if(!spotted && e.awareness!=Awareness::Idle){
   double freshest=-1.0;
   for(const auto& ally:enemies){
    if(&ally==&e || ally.hp<=0 || ally.squadId!=e.squadId)continue;
    if(std::hypot(ally.x-e.x,ally.y-e.y)>7.0)continue;
    if(ally.awarenessTimer>freshest && ally.awareness==Awareness::Alert){
     freshest=ally.awarenessTimer;e.lastKnownX=ally.lastKnownX;e.lastKnownY=ally.lastKnownY;
    }
   }
  }
  // Reassign roles on a bounded cadence when a squad loses a member or
  // suppression makes a flanker temporarily unsuitable. Stable enemy order
  // avoids frame-to-frame role oscillation and preserves deterministic runs.
  if(e.roleReassignmentTimer<=0){
   int activeIndex=0, activeCount=0;
   for(const auto& ally:enemies){
    if(ally.hp<=0 || ally.squadId!=e.squadId)continue;
    if(&ally==&e)activeIndex=activeCount;
    ++activeCount;
   }
   const int assigned=activeIndex%4;
   const int newRole=(assigned!=0 && (e.suppression>0.72 || (e.tacticalRole==3 && e.suppression>0.48)))?3:assigned;
   if(newRole!=e.tacticalRole){
    e.tacticalRole=newRole;e.tacticTimer=0;e.tacticalNavigationTimer=0;
   }
   e.roleReassignmentTimer=0.8+0.08*static_cast<double>(activeIndex);
  }
  // Select only reachable tactical destinations; avoid crowding squadmates.
  if(e.tacticTimer<=0 && spotted && !retreating){
   e.tacticTimer=0.65+0.11*e.tacticalRole;
   e.tacticalNavigationTimer=0;
   e.tacticalX=e.x;e.tacticalY=e.y;
   const int sx=(int)std::floor(e.x),sy=(int)std::floor(e.y);
   double best=1e9;
   // Single breadth-first search provides shortest distances to every reachable tile.
   // Candidate evaluation is O(1) instead of launching a BFS per candidate.
   const int gw=w.width(),gh=w.height();
   std::vector<int> distances;
   if(gw>0&&gh>0&&gw<=256&&gh<=256&&sx>=0&&sy>=0&&sx<gw&&sy<gh&&enemyCellClear(w,sx,sy)){
    distances.assign((size_t)gw*gh,-1);
    // Contiguous FIFO frontier avoids per-node allocations from std::queue.
    // Cache walkability only for visited neighbors, avoiding repeated collision checks.
    std::vector<int> frontier;
    frontier.reserve(std::min((size_t)gw*gh,(size_t)1600));
    std::vector<unsigned char> walkable((size_t)gw*gh,0); // 0 unknown, 1 blocked, 2 clear
    const int start=sy*gw+sx;
    distances[start]=0;walkable[start]=2;frontier.push_back(start);
    constexpr int ddx[4]={1,0,-1,0},ddy[4]={0,1,0,-1};
    for(size_t head=0;head<frontier.size();++head){
     const int cell=frontier[head];
     if(distances[cell]>=18)continue;
     const int cx=cell%gw,cy=cell/gw;
     for(int k=0;k<4;++k){
      const int nx=cx+ddx[k],ny=cy+ddy[k];
      if(nx<0||ny<0||nx>=gw||ny>=gh)continue;
      const int next=ny*gw+nx;
      if(distances[next]>=0||walkable[next]==1)continue;
      if(walkable[next]==0)walkable[next]=enemyCellClear(w,nx,ny)?2:1;
      if(walkable[next]!=2)continue;
      distances[next]=distances[cell]+1;frontier.push_back(next);
     }
    }
   }
   // Snapshot squad destination pointers once per tactical replan, rather than
   // scanning every enemy for each candidate position.
   std::vector<const Enemy*> squadmates;
   squadmates.reserve(4);
   for(const auto& ally:enemies)
    if(&ally!=&e && ally.hp>0 && ally.squadId==e.squadId) squadmates.push_back(&ally);
   auto consider=[&](int tx,int ty,double bias){
    if(tx<0||ty<0||tx>=gw||ty>=gh||distances.empty())return;
    const int distance=distances[ty*gw+tx];
    if(distance<0)return;
    double crowd=0;
    for(const Enemy* ally:squadmates)if(((ally->tacticalX-(tx+.5))*(ally->tacticalX-(tx+.5))+(ally->tacticalY-(ty+.5))*(ally->tacticalY-(ty+.5)))<3.0625)crowd+=10;
    // Prefer positions with a useful angle on the player; penalize clustering.
    const double playerRange=std::hypot(tx+.5-p.x,ty+.5-p.y);
    const double rangePenalty=(playerRange<2.0?12.0:playerRange>8.0?4.0:0.0);
    // Suppressed units favor positions shielded from the player.
    double suppressionPenalty=0.0;
    if(e.suppression>0.35){
     const double vx=p.x-(tx+.5),vy=p.y-(ty+.5);
     const int stepX=vx>=0?1:-1,stepY=vy>=0?1:-1;
     const bool protectedSide=(std::abs(vx)>=std::abs(vy))?w.solid(tx+stepX,ty):w.solid(tx,ty+stepY);
     if(!protectedSide)suppressionPenalty=9.0*e.suppression;
    }
    const double score=distance+bias+crowd+rangePenalty+suppressionPenalty;
    if(score<best){best=score;e.tacticalX=tx+.5;e.tacticalY=ty+.5;}
   };
   if(e.tacticalRole==1||e.tacticalRole==2){
    const double side=e.tacticalRole==1?-1.0:1.0;
    const double fx=goalX+side*(-dy/dist)*2.4-dx/dist*1.5;
    const double fy=goalY+side*(dx/dist)*2.4-dy/dist*1.5;
    for(int oy=-2;oy<=2;++oy)for(int ox=-2;ox<=2;++ox){
     const int tx=(int)std::floor(fx)+ox,ty=(int)std::floor(fy)+oy;
     consider(tx,ty,std::hypot(tx+.5-fx,ty+.5-fy)*3.0);
    }
   }else if(e.tacticalRole==3 || e.suppression>0.55){
    for(int oy=-4;oy<=4;++oy)for(int ox=-4;ox<=4;++ox){
     const int tx=sx+ox,ty=sy+oy;
     if(w.solid(tx,ty))continue;
     const bool cover=w.solid(tx+1,ty)||w.solid(tx-1,ty)||w.solid(tx,ty+1)||w.solid(tx,ty-1);
     const double pd=std::hypot(tx+.5-p.x,ty+.5-p.y);
     if(cover&&pd>2.0&&pd<9.0){
      // Solid adjacency alone is not cover: the obstacle must face the player.
      const double vx=p.x-(tx+.5),vy=p.y-(ty+.5);
      const int stepX=(vx>0)?1:-1,stepY=(vy>0)?1:-1;
      const bool facingCover=(std::abs(vx)>=std::abs(vy))?w.solid(tx+stepX,ty):w.solid(tx,ty+stepY);
      if(facingCover)consider(tx,ty,std::abs(pd-4.5)*.35);
     }
    }
   }
  }
  if(!spotted || retreating || e.suppression>0.70)e.windup=0;
  if(e.windup>0){
   if(!visible || dist>8.0 || dist<1.5 || playerHealth<=0)e.windup=0;
   else if(e.windup<=dt+1e-8){
    projectiles.push_back({e.x,e.y,dx/dist,dy/dist,3.0});
    e.windup=0;
   }else e.windup-=dt;
  }else if(visible&&dist>2.0&&dist<8.0&&e.rangedCooldown<=0&&playerHealth>0 && spotted && !retreating && e.suppression<0.65){
   // An audible/visible telegraph precedes every ranged attack.
   e.windup=0.42;
   const double base=profile.faction=="sentinels"?2.1:profile.faction=="spectres"?3.0:2.5;
   // Spread squad volleys deterministically to avoid unavoidable simultaneous fire.
   const size_t squadIndex=static_cast<size_t>(&e-enemies.data());
   e.rangedCooldown=base*(profile.enemyRoster=="guards"?0.83:profile.enemyRoster=="bruisers"?1.18:1.0)+e.suppression*0.8+(e.tacticalRole==3?-0.20:0.18*e.tacticalRole)+0.12*static_cast<double>(squadIndex%5);
  }
  // Attacks require unobstructed sight and close proximity. Per-enemy
  // cooldown prevents frame-rate-dependent damage and stacked instant hits.
  if(spotted&&!retreating&&dist<=1.15){
   if(e.attackCooldown<=0 && playerHealth>0){
    playerHealth=std::max(0,playerHealth-profile.enemyDamage);
    damageFlash=0.28;
    ++attacksLanded;
    e.attackCooldown=1.2;
   }
   continue;
  }
  double moveDx=targetX-e.x,moveDy=targetY-e.y;
  // Ranged units circle the player at medium range, avoiding predictable straight lines.
  // Evading after being hit takes priority; blocked paths still use the existing
  // collision-aware axis movement, never teleporting through geometry.
  if(spotted && !retreating && dist>2.0 && dist<8.0){
   const double direction=e.strafeDirection;
   const double lateral=(e.dodgeTimer>0)?2.0:0.65;
   moveDx+=(-dy/dist)*direction*lateral;
   moveDy+=(dx/dist)*direction*lateral;
  }
  // Roles diversify engagement: flankers seek side angles, cover units
  // hold their nearby defensive position rather than rushing the player.
  if(spotted && !retreating && dist>2.0 && dist<9.0 && e.tacticalRole!=0){
   const double tx=e.tacticalX-e.x,ty=e.tacticalY-e.y;
   if(std::hypot(tx,ty)>.45){moveDx=tx;moveDy=ty;}
   else if(e.tacticalRole==3){moveDx=0;moveDy=0;}
  }
  if(retreating){moveDx=targetX-e.x;moveDy=targetY-e.y;}
  // Route tactical movement around walls instead of steering into them.
  if(spotted && !retreating && e.tacticalRole!=0 && dist>2.0 && dist<9.0 && std::hypot(e.tacticalX-e.x,e.tacticalY-e.y)>.45){
   // Cache the next waypoint for 0.25 s instead of performing BFS every frame.
   // Refresh early once the waypoint is reached, and on tactical replanning.
   if(e.tacticalNavigationTimer<=0 || std::hypot(e.tacticalWaypointX-e.x,e.tacticalWaypointY-e.y)<.20){
    const auto path=routeCells(w,(int)std::floor(e.x),(int)std::floor(e.y),(int)std::floor(e.tacticalX),(int)std::floor(e.tacticalY));
    e.tacticalWaypointX=e.tacticalX;e.tacticalWaypointY=e.tacticalY;
    if(!path.empty()){
     const int next=path.front();
     e.tacticalWaypointX=next%w.width()+.5;e.tacticalWaypointY=next/w.width()+.5;
    }
    e.tacticalNavigationTimer=.25;
   }
   moveDx=e.tacticalWaypointX-e.x;moveDy=e.tacticalWaypointY-e.y;
  }
  // Yield briefly after repeated actor-to-actor obstruction; higher-priority
  // traffic is allowed through before the blocked actor retries.
  if(e.yieldTimer>0)continue;
  const double moveDist=std::hypot(moveDx,moveDy);
  if(moveDist<.001)continue;
  // Roster-specific movement pace uses the existing collision/navigation logic.
  const double rosterSpeed=profile.enemyRoster=="skirmishers" ? 1.18 :
                           profile.enemyRoster=="bruisers" ? 0.82 :
                           profile.enemyRoster=="guards" ? 0.94 : 1.0;
  const double step=std::min(profile.enemySpeed*rosterSpeed*dt*(1.0-0.45*e.suppression),(spotted&&!retreating)?std::max(0.0,dist-.75):moveDist);
  const double nx=e.x+moveDx/moveDist*step,ny=e.y+moveDy/moveDist*step;
  constexpr double r=0.19;
  auto clear=[&](double x,double y){return w.canOccupy(x,y,r);};
  const double oldX=e.x,oldY=e.y;
  // Deterministic reciprocal spacing: each actor checks both current and
  // already-updated positions. No RNG and no penetration of world geometry.
  constexpr double separation=0.38;
  bool actorBlocked=false;
  auto freeOfEnemies=[&](double x,double y){
   for(const auto& ally:enemies){
    if(&ally==&e || ally.hp<=0)continue;
    const double ax=x-ally.x,ay=y-ally.y;
    if(ax*ax+ay*ay<separation*separation){
     const double oldDx=e.x-ally.x,oldDy=e.y-ally.y;
     if(oldDx*oldDx+oldDy*oldDy>=separation*separation || ax*ax+ay*ay<=oldDx*oldDx+oldDy*oldDy+1e-10){actorBlocked=true;return false;}
    }
   }
   return true;
  };
  auto tryMove=[&](double x,double y){
   if(!clear(x,y)||!freeOfEnemies(x,y))return false;
   e.x=x;e.y=y;return true;
  };
  const bool movedX=tryMove(nx,e.y);
  const bool movedY=tryMove(e.x,ny);
  // When a corridor is crowded, attempt a bounded lateral sidestep.
  // The alternate is used only if it increases progress without overlap.
  if(!movedX&&!movedY && e.navigationRecovery<=0){
   const double lateralX=-moveDy/moveDist*step;
   const double lateralY=moveDx/moveDist*step;
   const double side=((static_cast<size_t>(&e-enemies.data())+static_cast<size_t>(e.navigationFailures))&1)?1.0:-1.0;
   if(!tryMove(oldX+side*lateralX,oldY+side*lateralY))
    tryMove(oldX-side*lateralX,oldY-side*lateralY);
  }
  e.lastMoveX=oldX;e.lastMoveY=oldY;
  e.moveRequested=true;
  if(std::hypot(e.x-oldX,e.y-oldY)>0.025){e.navigationFailures=0;e.navigationRecovery=0;e.congestionTicks=0;}
  // Collision on both axes invalidates the route immediately; do not wait
  // for a stale waypoint cache to expire.
  if(std::hypot(e.x-oldX,e.y-oldY)<1e-7){
   // Avoid repeating expensive failed searches every single simulation tick.
   // A short capped backoff also lets the next search observe changed targets.
   e.navigationFailures=std::min(8,e.navigationFailures+1);
   if(actorBlocked){
    e.congestionTicks=std::min(32,e.congestionTicks+1);
    // Squad members alternate right of way. Lower priority agents yield
    // for a bounded interval, avoiding endless simultaneous retries.
    const size_t index=static_cast<size_t>(&e-enemies.data());
    if(e.congestionTicks>=3 && ((index+static_cast<size_t>(e.congestionTicks/3))%3)!=0)
     e.yieldTimer=0.08+0.025*static_cast<double>(index%4);
   }else e.congestionTicks=0;
   e.navigationRecovery=std::min(0.4,0.06*e.navigationFailures);
   e.navigationTimer=e.navigationRecovery;
   e.tacticalNavigationTimer=e.navigationRecovery;
   e.retreatNavigationTimer=e.navigationRecovery;
  }
 }
}
