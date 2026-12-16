#include "sector_game.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace sector;
int main(){for(unsigned seed=0;seed<200;++seed){auto g=newGame(seed);assert(structurallyConnected(g));assert(g.weaponAmmo[0]==60&&g.weaponAmmo[1]==20);g.actors.clear();g.yaw=0;auto before=g.weaponAmmo[0];assert(fire(g));assert(g.weaponAmmo[0]==before-1);assert(g.muzzleFlash>0&&g.recoil>0);tick(g,.05);assert(g.recoil>=0&&g.muzzleFlash>=0);selectWeapon(g,1);before=g.weaponAmmo[1];for(int i=0;i<12;++i)tick(g,.05);assert(fire(g));assert(g.weaponAmmo[1]==before-1);g.weaponAmmo[1]=0;for(int i=0;i<12;++i)tick(g,.05);assert(!fire(g));g.actors.push_back({g.player,ActorType::Ammo,1,true,0});collect(g);assert(g.weaponAmmo[1]>0);}
std::puts("v0.17 weapon ammo/recoil/muzzle and 200-seed regression: passed");}
