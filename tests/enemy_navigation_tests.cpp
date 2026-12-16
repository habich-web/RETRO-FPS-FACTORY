#include "combat.hpp"
#include <cassert>
#include <cmath>
int main(){
 World maze={{"#########", "#...#...#", "#...#...#", "#.......#", "#########"}};
 Player p;p.x=6.5;p.y=1.5;
 Combat c;c.enemies={{2.5,1.5,3}};
 // A hidden enemy requires a credible last-known position before pursuing.
 c.enemies[0].awareness=Awareness::Investigating;
 c.enemies[0].awarenessTimer=20.0;
 c.enemies[0].lastKnownX=p.x;c.enemies[0].lastKnownY=p.y;
 const double initial=c.enemies[0].y;
 for(int i=0;i<180;++i)c.update(maze,p,.05);
 assert(c.enemies[0].y>initial+0.25); // routes toward the gap
 assert(c.attacksLanded==0 || c.enemies[0].x>4.0);
}
