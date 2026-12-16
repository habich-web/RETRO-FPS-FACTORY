#include "cathedral_geometry.hpp"
#include <cassert>
#include <cmath>
int main(){
 const auto p=cathedral::profile(9.0,0.0);
 assert(p.elevation(0,0)>p.elevation(.5,.5));
 assert(p.elevation(.5,.5)>p.elevation(.9,.9));
 for(int i=0;i<=100;i++){
  double t=-1.0+2.0*i/100.0;
  assert(std::abs(p.elevation(1,t)-p.spring)<1e-9);
  assert(std::abs(p.elevation(t,-1)-p.spring)<1e-9);
  assert(std::abs(p.elevation(t,.3)-p.elevation(-t,.3))<1e-9);
  assert(std::isfinite(p.elevation(t,t)));
 }
 for(int i=0;i<100;i++){
  double t=double(i)/100;
  auto r=cathedral::diagonalRib(p,-1,1,t);
  assert(std::abs(r.z-p.elevation(r.u,r.v))<1e-9);
 }
}
