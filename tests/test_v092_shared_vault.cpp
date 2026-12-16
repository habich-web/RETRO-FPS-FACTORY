#include "../engine/src/cathedral_geometry.hpp"
#include <cassert>
#include <cmath>
int main(){
 for(double floor: {0.,-3.,5.}) for(double height: {6.5,8.,12.,20.}) {
  auto p=cathedral::profile(floor+height,floor);
  assert(std::isfinite(p.spring)&&p.rise>0);
  assert(std::abs(p.elevation(1.,0.)-p.spring)<1e-9);
  assert(std::abs(p.elevation(0.,1.)-p.spring)<1e-9);
  assert(std::abs(p.elevation(0.,0.)-(p.spring+p.rise))<1e-9);
  assert(std::abs(p.elevation(.34,0.)-p.elevation(-.34,0.))<1e-9);
  assert(cathedral::archApex(p)<p.spring);
  assert(cathedral::archShoulder(p)<cathedral::archApex(p));
  assert(cathedral::buttressCrown(p)<p.spring);
 }
}
