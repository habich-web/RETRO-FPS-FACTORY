#include "world.hpp"
#include "player.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
int main(){
 World w=World::defaultWorld();assert(w.width()==12&&w.height()==8);
 assert(w.solid(-1,0)&&w.solid(0,0)&&!w.solid(2,2));
 Player p;p.look(100,100);assert(p.yaw>0&&p.pitch<0);
 p.look(0,100000);assert(p.pitch>=-1.35);
 Player q;q.x=1.5;q.y=1.5;q.yaw=3.141592653589793;
 for(int i=0;i<1000;i++)q.move(w,1,0,.016);
 assert(q.x>=1.19);assert(q.y>1.0);
 Player a,b;a.move(w,1,1,.01);b.move(w,1,0,.01);
 assert(std::hypot(a.x-2.5,a.y-2.5)<=std::hypot(b.x-2.5,b.y-2.5)+1e-9);
 std::cout<<"core tests passed\n";
}
