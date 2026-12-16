#include "../engine/src/cathedral_geometry.hpp"
#include <cassert>
#include <cmath>
int main(){
 for(double length: {5.0,6.0,12.0,18.0,30.0}){
  const auto b=cathedral::bays(length);
  assert(b.count>=1 && b.count<=3);
  assert(std::abs(b.boundary(0))<1e-12);
  assert(std::abs(b.boundary(b.count)-1.0)<1e-12);
  for(int i=0;i<b.count;++i){
   assert(b.boundary(i)<b.center(i));
   assert(b.center(i)<b.boundary(i+1));
  }
  for(int i=1;i<b.count;++i){assert(cathedral::station(b,i)>-1.0 && cathedral::station(b,i)<1.0);}
 }
}
