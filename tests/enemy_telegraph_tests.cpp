#include "combat.hpp"
#include <cassert>
int main(){
 World open={{"############", "#..........#", "#..........#", "############"}};
 Player p; p.x=8.5;p.y=1.5;
 Combat c;c.enemies={{3.5,1.5,3}};
 for(int i=0;i<21;++i)c.update(open,p,.05);
 assert(c.enemies[0].windup>0);
 assert(c.projectiles.empty());
 for(int i=0;i<10;++i)c.update(open,p,.05);
 assert(!c.projectiles.empty());
 // A staggered enemy cancels the charged shot.
 Combat s;s.enemies={{3.5,1.5,3}};
 for(int i=0;i<21;++i)s.update(open,p,.05);s.enemies[0].stagger=.5;
 s.update(open,p,.05);assert(s.enemies[0].windup==0);
 assert(s.projectiles.empty());
}
