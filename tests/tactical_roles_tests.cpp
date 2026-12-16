#include "combat.hpp"
#include <cassert>
int main(){
 Combat c; for(int i=0;i<12;++i){Enemy e{};e.tacticalRole=i%4;e.rangedCooldown=1.0+i%4*.33;c.enemies.push_back(e);}
 for(int i=0;i<12;++i){assert(c.enemies[i].tacticalRole==i%4);assert(c.enemies[i].rangedCooldown>=1.0);}
 return 0;
}
