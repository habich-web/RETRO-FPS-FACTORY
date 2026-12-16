#include "combat.hpp"
#include <cassert>
int main(){
 World w={{"############", "#..........#", "#..........#", "############"}};
 Player p;p.x=7.5;p.y=1.5;
 Combat c;c.enemies={{3.5,1.5,3}};
 assert(c.enemies[0].awareness==Awareness::Idle);
 c.update(w,p,.05);
 assert(c.enemies[0].awareness==Awareness::Alert);
 assert(c.enemies[0].awarenessTimer>0);
 Combat low;low.enemies={{5.5,1.5,1}};
 low.update(w,p,.05);
 assert(low.enemies[0].awareness==Awareness::Retreating);
 assert(low.enemies[0].retreatTimer>0);
 Combat sound;sound.enemies={{1.5,1.5,3}};sound.weaponFlash=.09;
 p.x=11.0;p.y=1.5;
 sound.update(w,p,.01);
 assert(sound.enemies[0].awareness==Awareness::Investigating);
}
