#include "world.hpp"
#include "architecture_collision.hpp"
#include <cassert>
#include <iostream>
int World::width() const {return rows.empty()?0:int(rows[0].size());}
int World::height() const {return int(rows.size());}
bool World::solid(int x,int y) const {return y<0||y>=height()||x<0||x>=width()||rows[y][x]=='#'||rows[y][x]=='W';}
int main(){
 World ew{{"#######","#.....#","#.#.#.#","#.....#","#######"}};
 World ns{{"#######","#..#..#","#.....#","#..#..#","#.....#","#######"}};
 World room{{"#######","#.....#","#.....#","#.....#","#######"}};
 assert(hasCompletePortalAssembly(ew,3,2));
 assert(hasCompletePortalAssembly(ns,3,2));
 assert(!hasCompletePortalAssembly(room,3,2));
 assert(!hasCompletePortalAssembly(ew,3,1));
 int n=0;for(auto b:architectureSolids(ew,3,2))if(isPortalLintel(ew,3,2,b))++n;
 assert(n==1);
 std::cout<<"PASS complete portal assembly and lintel ownership\n";
}
