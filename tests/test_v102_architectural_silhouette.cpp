#include "../engine/src/cathedral_geometry.hpp"
#include <cassert>
#include <cmath>
int main(){
 for(double h: {6.0,7.0,8.0,10.0,14.0}){
  const auto p=cathedral::profile(h,0.0);
  const double apex=cathedral::archApex(p);
  const double shoulder=cathedral::archShoulder(p);
  assert(shoulder<apex);
  assert(apex+.18+.48<p.spring-.16); // visible upper gallery, previously impossible
  assert(p.elevation(0,0)>p.spring);
  assert(std::abs(p.elevation(-.5,.3)-p.elevation(.5,-.3))<1e-10);
 }
}
