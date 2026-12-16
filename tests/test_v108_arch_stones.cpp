#include "../engine/src/cathedral_geometry.hpp"
#include <cassert>
#include <cmath>
int main(){
 for(double span:{5.0,9.0,15.0}){
  const auto b=cathedral::bays(span);
  assert(b.count>=1 && b.count<=3);
  for(int side:{-1,1}){
   double previous=2.0;
   for(int i=0;i<7;++i){
    const auto stone=cathedral::archStone(1.5,4.0,6.0,side,i);
    assert(stone.z1>stone.z0);
    assert(std::abs(stone.x1)<std::abs(stone.x0));
    assert(std::abs(stone.x0)<=previous+1e-9);
    previous=std::abs(stone.x1);
    if(i==0)assert(std::abs(stone.z0-4.0)<1e-9);
    if(i==6)assert(std::abs(stone.z1-6.0)<1e-9);
   }
  }
 }
}
