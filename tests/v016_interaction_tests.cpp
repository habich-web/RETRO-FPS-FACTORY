#include "sector_game.hpp"
#include "game_factory.hpp"
#include <cassert>
#include <cstdio>
using namespace sector;
int main(){
 for(unsigned seed=0;seed<200;++seed){auto g=newGame(seed);int switches=0,caches=0;for(auto &a:g.actors){switches+=a.type==ActorType::Switch;caches+=a.type==ActorType::Cache;}assert(switches>0&&caches>0);assert(structurallyConnected(g));tick(g,.016);assert(g.recoil==0);}
 auto g=newGame(21);int i=-1;for(int j=0;j<(int)g.actors.size();++j)if(g.actors[j].type==ActorType::Switch){i=j;break;}assert(i>=0);g.player=g.actors[i].position+V{-0.5,0};g.yaw=0;assert(interact(g));assert(g.switchesActivated==1&&!g.actors[i].active);assert(!interact(g));
 auto h=newGame(22);int c=-1;for(int j=0;j<(int)h.actors.size();++j)if(h.actors[j].type==ActorType::Cache){c=j;break;}assert(c>=0);h.actors={h.actors[c]};h.player=h.actors[0].position+V{-0.4,0};h.yaw=0;h.ammo=50;assert(fire(h));assert(h.cachesDestroyed==1&&!h.actors[0].active);assert(h.ammo==61);assert(h.recoil>0);tick(h,.05);assert(h.recoil>=0);
 auto m=factory::generate(123);m.mission="Activate control switches and extract";auto mg=newGame(m.levelSeed);factory::apply(mg,m);assert(mg.missionKind==MissionKind::ActivateSwitches);assert(!objectiveSatisfied(mg));mg.switchesActivated=mg.missionTarget;assert(objectiveSatisfied(mg));
 std::puts("v0.16 switches, destructible caches, recoil, 200 seeds: passed");
}
