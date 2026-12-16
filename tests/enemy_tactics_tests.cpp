#include "combat.hpp"
#include <cassert>
#include <cmath>
int main(){
 World open={{"############", "#..........#", "#..........#", "#..........#", "############"}};
 Player p; p.x=8.5;p.y=2.5;p.yaw=3.141592653589793;
 Combat c; c.enemies={{5.5,2.5,3}};
 assert(c.shoot(open,p));
 assert(c.enemies[0].dodgeTimer>0);
 assert(c.enemies[0].hp==2);
 const double oldY=c.enemies[0].y;
 for(int i=0;i<12;++i)c.update(open,p,.05);
 assert(std::abs(c.enemies[0].y-oldY)>.01); // dodges sideways after stagger
 assert(c.enemies[0].x>1 && c.enemies[0].x<11);
 World blocked={{"############", "#....#.....#", "#....#.....#", "#....#.....#", "############"}};
 Combat b;b.enemies={{4.5,2.5,3}};
 Player q;q.x=7.5;q.y=2.5;
 for(int i=0;i<100;++i)b.update(blocked,q,.05);
 assert(b.enemies[0].x<5.0); // no walking through a solid barrier
}
