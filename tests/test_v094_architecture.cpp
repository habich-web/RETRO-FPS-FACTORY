#include "../engine/src/cathedral_geometry.hpp"
#include <cassert>
#include <cmath>
#include <algorithm>
int main(){
 for(double floor : {-4.,0.,2.}) for(double height : {3.,5.,8.,14.,24.}) {
  auto p=cathedral::profile(floor+height,floor);
  assert(std::isfinite(p.spring)&&std::isfinite(p.rise));
  assert(p.rise>=0 && p.spring>=floor);
  assert(cathedral::archShoulder(p)<cathedral::archApex(p));
  assert(cathedral::archApex(p)<p.spring);
  assert(cathedral::buttressCrown(p)<p.spring);
  for(int u=-10;u<=10;++u) for(int v=-10;v<=10;++v){
   double z=p.elevation(u/10.,v/10.);
   assert(std::isfinite(z));
   assert(z>=p.spring-1e-9 && z<=p.spring+p.rise+1e-9);
   assert(std::abs(z-p.elevation(-u/10.,-v/10.))<1e-9);
  }
  for(double length : {2.,6.,12.,18.,30.}) {
   auto b=cathedral::bays(length);
   assert(b.count>=1 && b.count<=3);
   for(int i=0;i<b.count;++i) assert(b.boundary(i)<b.center(i)&&b.center(i)<b.boundary(i+1));
   for(int i=1;i<=b.count;++i) assert(cathedral::station(b,i)>cathedral::station(b,i-1));
  }
 }
}
