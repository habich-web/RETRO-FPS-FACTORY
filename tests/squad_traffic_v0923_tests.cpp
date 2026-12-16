#include "combat.hpp"
#include <cassert>
#include <cmath>
int main(){
 const World maze{{"#################","#...............#","#.#####.#######.#","#.....#.........#","#####.#.#######.#","#.....#.........#","#.#############.#","#...............#","#################"}};
 Player p;p.x=15.5;p.y=7.5;
 Combat c;
 for(int i=0;i<24;++i){
  Enemy e{1.5+0.40*i,1.5,3};
  e.awareness=Awareness::Investigating;e.awarenessTimer=1000;
  e.lastKnownX=p.x;e.lastKnownY=p.y;e.squadId=i/4;
  c.enemies.push_back(e);
 }
 double total=0;
 for(int tick=0;tick<650;++tick){
  const auto before=c.enemies;
  c.update(maze,p,.03);
  for(size_t i=0;i<c.enemies.size();++i){
   const auto& e=c.enemies[i];
   assert(std::isfinite(e.x)&&std::isfinite(e.y));
   for(double dx:{-.19,.19})for(double dy:{-.19,.19})
    assert(!maze.solid((int)std::floor(e.x+dx),(int)std::floor(e.y+dy)));
   for(size_t j=0;j<i;++j)
    assert(std::hypot(e.x-c.enemies[j].x,e.y-c.enemies[j].y)>=.379);
   total+=std::hypot(e.x-before[i].x,e.y-before[i].y);
  }
 }
 assert(total>1.0);
}
