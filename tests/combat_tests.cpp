#include "combat.hpp"
#include <cassert>
#include <cmath>
int main(){
 World w=World::defaultWorld();Player p;p.x=2.5;p.y=2.5;p.yaw=0;
 Combat c;c.enemies={{4.5,2.5,3}};
 assert(c.shoot(w,p));assert(c.hits==1&&c.enemies[0].hp==2);
 assert(c.shoot(w,p));assert(c.shoot(w,p));assert(c.kills==1);
 assert(!c.shoot(w,p));
 p.yaw=3.141592653589793;Combat away;away.enemies={{4.5,2.5,3}};assert(!away.shoot(w,p));
 World blocked=World::defaultWorld();blocked.rows[2][3]='#';p.yaw=0;
 Combat b;b.enemies={{4.5,2.5,3}};assert(!b.shoot(blocked,p));
}
