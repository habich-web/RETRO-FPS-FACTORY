#include "sector_game.hpp"
#include <cassert>
#include <iostream>
int main(){for(unsigned seed=1;seed<=200;++seed){auto g=sector::newGame(seed);bool found=false;for(auto& a:g.actors)if(a.type==sector::ActorType::Barrel)found=true;assert(found);g.weapon=0;g.weaponAmmo[0]=18;g.magazines[0]=0;assert(!sector::fire(g));assert(g.reloadTimer>0);assert(g.magazines[0]==12);assert(g.weaponAmmo[0]==18);for(int i=0;i<40;++i)sector::tick(g,.05);assert(sector::fire(g));assert(g.weaponAmmo[0]==17&&g.magazines[0]==11);for(int i=0;i<40;++i)sector::tick(g,.05);g.magazines[0]=0;assert(!sector::fire(g));assert(g.magazines[0]==12);assert(g.weaponAmmo[0]==17);}std::cout<<"v0.18.1: 200-seed reload, ammo, barrel regression passed\n";}
