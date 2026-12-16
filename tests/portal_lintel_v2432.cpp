#include "world.hpp"
#include "architecture_collision.hpp"
#include <cassert>
#include <iostream>
int World::width() const {return rows.empty()?0:int(rows[0].size());}
int World::height() const {return int(rows.size());}
bool World::solid(int x,int y) const {return y<0||y>=height()||x<0||x>=width()||rows[y][x]=='#'||rows[y][x]=='W';}
int main(){
 World ew{{"#######","#.....#","#.#.#.#","#.....#","#######"}};
 // Middle tile (3,2) is walkable and has solid walls west/east.
 int n=0;for(auto b:architectureSolids(ew,3,2))if(isPortalLintel(ew,3,2,b))++n;
 assert(n==1);
 assert(architectureSolids(ew,3,1).empty() || [&](){
  for(auto b:architectureSolids(ew,3,1))if(isPortalLintel(ew,3,1,b))return false;
  return true;
 }());
 World ns{{"#######","#..#..#","#.....#","#..#..#","#.....#","#######"}};
 n=0;for(auto b:architectureSolids(ns,3,2))if(isPortalLintel(ns,3,2,b))++n;
 assert(n==1);
 World room{{"#######","#.....#","#.....#","#.....#","#######"}};
 n=0;for(auto b:architectureSolids(room,3,2))if(isPortalLintel(room,3,2,b))++n;
 assert(n==0);
 std::cout<<"PASS real east-west and north-south portals; reject open rooms\n";
}
