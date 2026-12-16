#include "combat.hpp"
#include <cassert>
#include <cmath>
#include <vector>
#include <string>
static void run(const World& w, double ex,double ey,double px,double py,int count){
 Player p;p.x=px;p.y=py;
 Combat c;
 for(int i=0;i<count;++i){
  Enemy e{ex,ey,3};e.awareness=Awareness::Investigating;e.awarenessTimer=100;
  e.lastKnownX=px;e.lastKnownY=py;c.enemies.push_back(e);
 }
 for(int tick=0;tick<450;++tick){
  c.update(w,p,.04);
  for(const auto& e:c.enemies){
   assert(std::isfinite(e.x)&&std::isfinite(e.y));
   assert(e.navigationFailures>=0&&e.navigationFailures<=8);
   constexpr double r=.19;
   for(double dx:{-r,r})for(double dy:{-r,r})
    assert(!w.solid((int)std::floor(e.x+dx),(int)std::floor(e.y+dy)));
  }
 }
 assert(c.enemies.front().x>ex+.3 || c.enemies.front().y>ey+.3);
}
int main(){
 World narrow={{"#############","#...........#","###########.#","#...........#","#.###########","#...........#","#############"}};
 run(narrow,1.5,1.5,11.5,5.5,12);
 World maze={{"#############","#...#.......#","#.#.#.#####.#","#.#...#.....#","#.#####.###.#","#.......#...#","#############"}};
 run(maze,1.5,1.5,11.5,5.5,12);
}
