#include "player.hpp"
#include <cassert>
#include <cmath>
int main(){
 World w=World::defaultWorld();
 w.upperFloor.upper={"############","############","##TTB#######","##BBB#######","############","############","############","############"};
 Player p;p.x=2.5;p.y=2.5;
 assert(p.toggleDeck(w));assert(p.onUpper);assert(std::abs(p.elevation-1.6)<1e-6);
 p.yaw=0;p.move(w,1,0,.05);assert(p.onUpper);
 assert(p.toggleDeck(w));assert(!p.onUpper);
 p.x=5.5;assert(!p.toggleDeck(w));
}
