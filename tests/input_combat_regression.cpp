#include "world.hpp"
#include "player.hpp"
#include "combat.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
int main(){
 World w=World::defaultWorld();
 Player p;p.x=2.5;p.y=2.5;p.yaw=0;
 p.look(400,0);assert(std::abs(p.yaw-1.)<1e-9);
 p.look(0,-200);assert(p.pitch>0);
 p.look(0,100000);assert(p.pitch>=-1.35);
 p.pitch=0;p.yaw=0;
 Combat c;c.enemies={{4.5,2.5,3}};
 assert(c.shoot(w,p));assert(c.hits==1);
 assert(c.shoot(w,p));assert(c.shoot(w,p));assert(c.kills==1);
 assert(!c.shoot(w,p));assert(c.kills==1);
 p.pitch=1.0;Combat high;high.enemies={{4.5,2.5,3}};
 assert(!high.shoot(w,p));
 // Solid walls must block hits even when an enemy is directly behind them.
 World wall={ {"########", "#..#...#", "#..#...#", "########"} };
 Player q;q.x=2.5;q.y=1.5;q.yaw=0;
 Combat blocked;blocked.enemies={{5.5,1.5,3}};
 assert(!blocked.shoot(wall,q));
 // Collision and normalized diagonal speed.
 Player a,b;a.x=1.5;a.y=1.5;b=a;
 a.move(w,1,1,.016);b.move(w,1,0,.016);
 assert(std::hypot(a.x-1.5,a.y-1.5)<=std::hypot(b.x-1.5,b.y-1.5)+1e-9);
 // Large mouse movement must not cause unbounded yaw growth.
 Player spin;spin.look(1e9,0);assert(std::abs(spin.yaw)<=3.141592653589794);
 // A large frame cannot tunnel through the wall and diagonal movement slides.
 World corridor={{"########", "#..#...#", "#..#...#", "#..#...#", "########"}};
 Player runner;runner.x=2.5;runner.y=2.5;runner.yaw=0;
 for(int i=0;i<30;++i)runner.move(corridor,1,0,.05);
 assert(runner.x<=3.0-runner.radius+1e-8);
 Player sliding;sliding.x=2.75;sliding.y=1.5;sliding.yaw=0;
 sliding.move(corridor,1,1,.05);
 assert(sliding.x<=3.0-sliding.radius+1e-8);
 assert(sliding.y>1.5);
 std::cout<<"input/combat regression passed\n";
}
