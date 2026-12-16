#include "combat.hpp"
#include <cassert>
#include <cmath>
int main(){
 World maze={{"#########", "#...#...#", "#...#...#", "#.......#", "#########"}};
 Player p;p.x=6.5;p.y=1.5;
 Combat c;c.enemies={{2.5,1.5,3}};
 const double x=c.enemies[0].x,y=c.enemies[0].y;
 for(int i=0;i<80;++i)c.update(maze,p,.05);
 assert(std::hypot(c.enemies[0].x-x,c.enemies[0].y-y)<.001);
 assert(c.enemies[0].awareness==Awareness::Idle);
 c.enemies[0].awareness=Awareness::Investigating;
 c.enemies[0].awarenessTimer=20;
 c.enemies[0].lastKnownX=p.x;c.enemies[0].lastKnownY=p.y;
 for(int i=0;i<180;++i)c.update(maze,p,.05);
 assert(c.enemies[0].y>y+.25);
}
