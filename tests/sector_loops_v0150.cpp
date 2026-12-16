#include "sector_world.hpp"
#include "sector_game.hpp"
#include <cassert>
#include <vector>
#include <queue>
#include <cstdio>
using namespace sector;
static bool hasCycle(const World& w){
 std::vector<bool> seen(w.rooms.size());
 std::queue<std::pair<int,int>> q;q.push({w.start,-1});seen[w.start]=true;
 while(!q.empty()){
  auto [u,parent]=q.front();q.pop();
  for(const auto& wall:w.rooms[u].walls){int v=wall.neighbor;if(v<0)continue;
   if(!seen[v]){seen[v]=true;q.push({v,u});}
   else if(v!=parent)return true;
  }
 }
 return false;
}
int main(){for(unsigned seed=0;seed<200;++seed){
 World w=generate(seed);assert(connected(w));assert(hasCycle(w));
 auto g=newGame(seed);assert(structurallyConnected(g));
 assert(g.world.rooms.size()>=50);
 int outdoor=0;for(const auto& r:g.world.rooms)outdoor+=r.outdoor;
 assert(outdoor>=24);
 }std::puts("v0.15 physical loop geometry across 200 seeds: passed");}
