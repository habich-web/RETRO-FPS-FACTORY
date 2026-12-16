#include "combat.hpp"
#include <cassert>
#include <cmath>
#include <vector>
static void scenario(const World& w,double px,double py){
 Player p;p.x=px;p.y=py;
 Combat c;
 for(int i=0;i<4;++i){
  Enemy e{1.5+0.45*i,1.5,3};
  e.awareness=Awareness::Investigating;e.awarenessTimer=100;
  e.lastKnownX=px;e.lastKnownY=py;e.squadId=i/4;
  c.enemies.push_back(e);
 }
 for(int tick=0;tick<450;++tick){
  c.update(w,p,.04);
  for(size_t i=0;i<c.enemies.size();++i){
   const auto& e=c.enemies[i];
   assert(std::isfinite(e.x)&&std::isfinite(e.y));
   constexpr double r=.19;
   for(double dx:{-r,r})for(double dy:{-r,r})
    assert(!w.solid((int)std::floor(e.x+dx),(int)std::floor(e.y+dy)));
   for(size_t j=0;j<i;++j){
    const auto& a=c.enemies[j];
    assert(std::hypot(e.x-a.x,e.y-a.y)>=.379);
   }
  }
 }
}
int main(){
 scenario(World{{"#############","#...........#","###########.#","#...........#","#.###########","#...........#","#############"}},11.5,5.5);
 scenario(World{{"#############","#...#.......#","#.#.#.#####.#","#.#...#.....#","#.#####.###.#","#.......#...#","#############"}},11.5,5.5);
}
