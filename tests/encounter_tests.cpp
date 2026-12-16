#include "combat.hpp"
#include <cassert>
#include <cmath>
int main(){
 World w=World::defaultWorld();Player p;p.x=2.5;p.y=2.5;
 GameProfile g;g.enemyDensity=5;
 for(const auto* style:{"ambush","patrol","siege","skirmish"}){
  g.encounterStyle=style;
  auto a=Combat::populate(w,p,g),b=Combat::populate(w,p,g);
  assert(a.enemies.size()==b.enemies.size());
  assert(!a.enemies.empty());
  for(size_t i=0;i<a.enemies.size();++i){
   assert(a.enemies[i].x==b.enemies[i].x&&a.enemies[i].y==b.enemies[i].y);
   assert(!w.solid((int)a.enemies[i].x,(int)a.enemies[i].y));
   assert(std::hypot(a.enemies[i].x-p.x,a.enemies[i].y-p.y)>2.5);
  }
 }
}
