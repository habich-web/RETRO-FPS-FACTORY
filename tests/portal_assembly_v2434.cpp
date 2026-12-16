#include "world.hpp"
#include "architecture_collision.hpp"
#include <cassert>
#include <iostream>
int World::width() const{return rows.empty()?0:int(rows[0].size());}
int World::height() const{return int(rows.size());}
bool World::solid(int x,int y) const{return y<0||y>=height()||x<0||x>=width()||rows[y][x]=='#'||rows[y][x]=='W';}
int main(){
 World ew{{"#######","#.....#","#.#.#.#","#.....#","#######"}};
 World ns{{"#######","#..#..#","#.....#","#..#..#","#.....#","#######"}};
 World room{{"#######","#.....#","#.....#","#.....#","#######"}};
 auto a=findPortalAssembly(ew,3,2),b=findPortalAssembly(ns,3,2);
 assert(a.valid&&a.alongX&&b.valid&&!b.alongX);
 assert(a.lintel.z0==.88&&b.lintel.z1==.99);
 assert(!findPortalAssembly(room,3,2).valid);
 assert(!findPortalAssembly(ew,3,1).valid);
 for(const auto& box:architectureSolids(ew,3,2)){
  const bool isLintel=isPortalLintel(ew,3,2,box);
  assert(isLintel==(box.z0==.88));
 }
 std::cout<<"PASS complete portal ownership, orientations and exact lintel identity\n";
}
