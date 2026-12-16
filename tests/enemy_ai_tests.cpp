#include "combat.hpp"
#include <cassert>
#include <cmath>
int main(){
 World open={{"########", "#......#", "#......#", "########"}};
 Player p;p.x=5.5;p.y=1.5;
 Combat c;c.enemies={{2.5,1.5,3}};
 c.update(open,p,.05);assert(c.enemies[0].x>2.5);
 double moved=c.enemies[0].x; c.update(open,p,0);assert(c.enemies[0].x==moved);
 c.update(open,p,-1);assert(c.enemies[0].x==moved);
 World blocked={{"########", "#..#...#", "#..#...#", "########"}};
 Combat b;b.enemies={{2.5,1.5,3}};b.update(blocked,p,.05);assert(b.enemies[0].x==2.5);
 Combat dead;dead.enemies={{2.5,1.5,0}};dead.update(open,p,.05);assert(dead.enemies[0].x==2.5);
 Combat close;close.enemies={{5.1,1.5,3}};close.update(open,p,.05);assert(close.enemies[0].x==5.1);
}
