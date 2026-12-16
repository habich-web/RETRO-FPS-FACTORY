#include "combat.hpp"
#include <cassert>
int main(){
 World w={{"############", "#..........#", "#..........#", "############"}};
 Player p;p.x=7.5;p.y=1.5;
 Combat c;c.enemies={{5.5,1.5,3},{2.5,1.5,3}};
 c.update(w,p,0.05);
 assert(c.enemies[0].awareness==Awareness::Alert);
 assert(c.enemies[1].awareness==Awareness::Alert || c.enemies[1].awareness==Awareness::Investigating);
 Enemy e;e.suppression=0.9;e.hp=2;e.x=5.5;e.y=1.5;
 Combat d;d.enemies.push_back(e);d.update(w,p,0.05);
 assert(d.enemies[0].suppression<0.9);
 assert(d.enemies[0].suppression>=0);
}
