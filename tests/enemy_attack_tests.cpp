#include "combat.hpp"
#include <cassert>
int main(){
 World open={{"########", "#......#", "#......#", "########"}};
 Player p;p.x=4.5;p.y=1.5;
 Combat c;c.enemies={{3.5,1.5,3}};
 c.update(open,p,.05);assert(c.playerHealth==88&&c.attacksLanded==1);
 for(int i=0;i<20;++i)c.update(open,p,.05);
 assert(c.playerHealth==88); // attack cooldown
 for(int i=0;i<10;++i)c.update(open,p,.05);
 assert(c.playerHealth==76);
 World blocked={{"########", "#..#...#", "#..#...#", "########"}};
 Combat b;b.enemies={{2.5,1.5,3}};b.update(blocked,p,.05);
 assert(b.playerHealth==100);
 Combat dead;dead.enemies={{3.5,1.5,0}};dead.update(open,p,.05);
 assert(dead.playerHealth==100);
 Combat lethal;lethal.enemies={{3.5,1.5,3}};
 for(int i=0;i<350;++i)lethal.update(open,p,.05);
 assert(lethal.playerHealth==0&&lethal.playerDead());
 lethal.resetPlayer();assert(lethal.playerHealth==100&&!lethal.playerDead());
}
