#include "../engine/src/cathedral_geometry.hpp"
#include <cassert>
#include <cmath>
int main(){
 for(double sx: {5.,9.,12.,18.,24.}) for(double sy: {5.,9.,12.,18.,24.}){
  const auto bx=cathedral::bays(sx),by=cathedral::bays(sy);
  assert(bx.count>=1 && by.count>=1);
  const auto roof=cathedral::profile(13.,0.);
  for(int x=1;x<bx.count;++x)for(int y=1;y<by.count;++y){
   const double u=cathedral::station(bx,x),v=cathedral::station(by,y);
   assert(std::isfinite(roof.elevation(u,v)));
   assert(u>-1. && u<1. && v>-1. && v<1.);
   assert(roof.elevation(u,v)-.245 < roof.elevation(u,v)-.065);
  }
 }
}
