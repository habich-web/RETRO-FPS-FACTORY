#include "../engine/src/cathedral_geometry.hpp"
#include <cassert>
#include <cmath>
int main(){
 for(double length: {6.,12.,18.,24.,36.}){
  auto b=cathedral::bays(length);
  for(int i=1;i<b.count;++i){
   double station=cathedral::station(b,i);
   assert(std::abs(station-(-1.+2.*b.boundary(i)))<1e-12);
   assert(station>-1. && station<1.);
  }
 }
 for(double floor: {0.,3.,8.}){
  auto p=cathedral::profile(floor+9.,floor);
  assert(std::isfinite(p.elevation(.985,.25)));
  assert(p.elevation(.985,.25)>floor);
 }
}
