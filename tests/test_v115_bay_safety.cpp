#include "cathedral_geometry.hpp"
#include <cassert>
#include <cmath>
#include <limits>
int main(){
 using cathedral::bays;
 assert(bays(-100).count==1);
 assert(bays(0).count==1);
 assert(bays(std::numeric_limits<double>::quiet_NaN()).count==1);
 assert(bays(std::numeric_limits<double>::infinity()).count==1);
 assert(bays(-std::numeric_limits<double>::infinity()).count==1);
 assert(bays(5.99).count==1);
 assert(bays(11.99).count==1);
 assert(bays(12).count==2);
 assert(bays(17.99).count==2);
 assert(bays(18).count==3);
 assert(bays(1e300).count==3);
 for(double x: {5.0, 12.0, 24.0}){
  auto b=bays(x); assert(b.count>=1&&b.count<=3);
  for(int i=0;i<b.count;i++) assert(b.center(i)>b.boundary(i)&&b.center(i)<b.boundary(i+1));
 }
}
