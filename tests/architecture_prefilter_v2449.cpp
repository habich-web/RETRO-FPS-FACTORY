#include "world.hpp"
#include "architecture_collision.hpp"
#include "reference_architecture_v2449.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
int World::width() const {return rows.empty()?0:int(rows[0].size());}
int World::height() const {return int(rows.size());}
bool World::solid(int x,int y) const {return y<0||y>=height()||x<0||x>=width()||rows[y][x]=='#'||rows[y][x]=='W';}
int main(){
 for(int seed=0;seed<32;++seed){
  World w;w.rows.assign(36,std::string(36,'.'));
  for(int y=0;y<36;++y)for(int x=0;x<36;++x)
   if(x==0||y==0||x==35||y==35||((x*31+y*17+seed*13+x*y*7)%19)<5)w.rows[y][x]='#';
  for(int y=1;y<35;++y)for(int x=1;x<35;++x){
   const auto expected=referenceArchitectureSolids(w,x,y);
   const auto actual=architectureSolids(w,x,y);
   assert(expected.size()==actual.size());
   if(!expected.empty())assert(mayHaveArchitectureSolids(w,x,y));
   for(size_t i=0;i<actual.size();++i){
    const auto a=actual[i],b=expected[i];
    assert(a.x0==b.x0&&a.x1==b.x1&&a.y0==b.y0&&a.y1==b.y1&&a.z0==b.z0&&a.z1==b.z1);
   }
  }
 }
 std::cout<<"PASS 36,992 tile comparisons against original collision geometry\n";
}
