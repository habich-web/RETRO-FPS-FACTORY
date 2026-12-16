#include "world.hpp"
#include "precision_geometry.hpp"
#include <cassert>
#include <queue>
#include <vector>
#include <cmath>
int main(){
 World w{{"#######","#.....#","#.##..#","#.#...#","#.....#","#.....#","#######"}};
 const auto shape=precision::footprint(w,2,2);
 assert(shape.size()>=3);
 assert(!w.solidPoint(2.1,2.1));assert(w.solidPoint(2.8,2.8));
 assert(w.canOccupy(2.14,2.14,.07));assert(!w.canOccupy(2.30,2.30,.20));
 assert(w.clearSegment(1.8,2.1,2.1,1.8));assert(!w.clearSegment(1.8,2.7,2.7,2.7));
 assert(!w.clearSegment(1.5,1.5,4.5,4.5));
 for(int k=0;k<4;++k){ // all four corner orientations on symmetric isolated wall
  World s{{"#####","#...#","#.#.#","#...#","#####"}};
  assert(s.canOccupy(2.1,2.1,.04));
  assert(s.canOccupy(2.9,2.1,.04));
  assert(s.canOccupy(2.1,2.9,.04));
  assert(s.canOccupy(2.9,2.9,.04));
  assert(!s.canOccupy(2.5,2.5,.04));
 }
 // Player-radius-aware BFS on a generated-style map; no unreachable exit.
 World path{{"#########","#.......#","#.#####.#","#.......#","#########"}};
 std::queue<std::pair<int,int>> q;q.push({1,1});std::vector<int> seen(path.width()*path.height());seen[1+path.width()]=1;
 while(!q.empty()){auto [x,y]=q.front();q.pop();for(auto [dx,dy]:std::vector<std::pair<int,int>>{{1,0},{-1,0},{0,1},{0,-1}}){int nx=x+dx,ny=y+dy;
 if(nx<0||ny<0||nx>=path.width()||ny>=path.height())continue;
 int index=ny*path.width()+nx;if(seen[index])continue;
 if(path.canTraverse(x+.5,y+.5,nx+.5,ny+.5,.18)){seen[index]=1;q.push({nx,ny});}
 }}assert(seen[3*path.width()+7]);
}
