#include "combat.hpp"
#include <cassert>
int main(){
 World w=World::defaultWorld();Player p;Combat c;
 c.selectWeapon(2);assert(c.weapon==2);c.selectWeapon(99);assert(c.weapon==2);
 c.ammo=1;assert(!c.fire(w,p));assert(c.ammo==0);assert(!c.fire(w,p));
 c.pickups.push_back({p.x,p.y,true,true});c.playerHealth=70;c.update(w,p,.016);
 assert(c.playerHealth==95&&c.pickupsCollected==1&&!c.pickups[0].active);
 c.pickups.push_back({p.x,p.y,false,true});c.update(w,p,.016);
 assert(c.ammo==20&&c.pickupsCollected==2);
 c.projectiles.push_back({p.x+.1,p.y,0,0,1});c.update(w,p,.016);
 assert(c.playerHealth==87&&c.projectiles.empty());
 World blocked=World::defaultWorld();Combat e;e.projectiles.push_back({3.9,3.5,1,0,1});
 Player far;far.x=6.5;far.y=3.5;e.update(blocked,far,.05);assert(e.playerHealth==100);
}
