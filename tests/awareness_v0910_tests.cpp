#include "combat.hpp"
#include <cassert>
#include <cmath>
int main(){
 World w={{"############", "#..........#", "#..........#", "############"}};
 Player p;p.x=7.5;p.y=1.5;
 Combat c;c.enemies={{3.5,1.5,1}};
 c.update(w,p,.05);
 assert(c.enemies[0].awareness==Awareness::Retreating);
 assert(std::isfinite(c.enemies[0].retreatX));
 for(int i=0;i<20;++i)c.update(w,p,.05);
 assert(c.enemies[0].hp==1);
 Combat sound;sound.enemies={{1.5,1.5,3}};sound.weaponFlash=.09;p.x=11.0;
 sound.update(w,p,.01);
 assert(sound.enemies[0].awareness==Awareness::Investigating);
}
