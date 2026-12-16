#include "sector_game.hpp"
#include "game_factory.hpp"
#include <cassert>
#include <cstdio>
int main(){
 for(unsigned seed=0;seed<200;++seed){
  auto p=factory::generate(seed);auto g=sector::newGame(p.levelSeed);factory::apply(g,p);
  assert(sector::structurallyConnected(g));assert(g.missionTarget>=0);
  auto same=sector::newGame(p.levelSeed);factory::apply(same,p);
  assert(g.missionKind==same.missionKind&&g.missionTarget==same.missionTarget);
  assert(g.actors.size()==same.actors.size());
  sector::tick(g,.016);assert(g.health>=0);
 }
 auto p=factory::generate(1);p.mission="Recover intelligence keys and extract";
 auto g=sector::newGame(p.levelSeed);factory::apply(g,p);
 assert(g.missionKind==sector::MissionKind::RecoverIntel);assert(!sector::objectiveSatisfied(g));
 sector::collect(g);assert(g.intelCollected>=2);assert(sector::objectiveSatisfied(g));
 p.mission="Eliminate the target quota and extract";
 auto h=sector::newGame(p.levelSeed);factory::apply(h,p);
 assert(h.missionKind==sector::MissionKind::EliminateQuota);h.kills=h.missionTarget;assert(sector::objectiveSatisfied(h));
 std::puts("v0.14 mission, AI and generation regression: passed");
}
