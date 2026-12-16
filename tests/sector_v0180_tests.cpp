#include "sector_game.hpp"
#include <cassert>
#include <iostream>
using namespace sector;
int main(){for(unsigned seed=1;seed<=200;seed++){auto g=newGame(seed);assert(structurallyConnected(g));bool barrel=false;for(auto &a:g.actors)if(a.type==ActorType::Barrel)barrel=true;assert(barrel);g.weaponAmmo[0]=20;g.magazines[0]=0;assert(reload(g));assert(g.magazines[0]==12);assert(g.weaponAmmo[0]==20);assert(!fire(g));tick(g,.05);assert(g.reloadTimer>0);for(int i=0;i<40;i++)tick(g,.05);g.health=100;assert(fire(g));assert(g.magazines[0]==11);assert(g.impactFlash>=0);for(auto &a:g.actors)if(a.type==ActorType::Enemy){assert(int(a.aiState)>=0&&int(a.aiState)<=5);break;}}std::cout<<"v0.18: 200 seed barrel/reload/state tests passed\n";}
