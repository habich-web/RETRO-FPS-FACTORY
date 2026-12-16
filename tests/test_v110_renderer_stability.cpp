#include "../engine/src/cathedral_geometry.hpp"
#include <cassert>
#include <cmath>
#include <limits>
#include <iostream>
int main(){
 using cathedral::hasVaultCanopy;
 assert(hasVaultCanopy(false,72,4,12,12,8));
 assert(hasVaultCanopy(false,73,5,5,5,6.5));
 assert(!hasVaultCanopy(true,72,4,12,12,8));
 assert(!hasVaultCanopy(false,71,4,12,12,8));
 assert(!hasVaultCanopy(false,72,3,12,12,8));
 assert(!hasVaultCanopy(false,72,4,4.99,12,8));
 assert(!hasVaultCanopy(false,72,4,12,12,6.49));
 const auto nan=std::numeric_limits<double>::quiet_NaN();
 const auto inf=std::numeric_limits<double>::infinity();
 assert(!hasVaultCanopy(false,72,4,nan,12,8));
 assert(!hasVaultCanopy(false,72,4,12,inf,8));
 assert(!hasVaultCanopy(false,72,4,12,12,nan));
 for(int side:{-1,1})for(int i=0;i<7;++i){
  const auto a=cathedral::archStone(2.0,3.0,4.0,side,i);
  assert(std::isfinite(a.x0)&&std::isfinite(a.x1)&&std::isfinite(a.z0)&&std::isfinite(a.z1));
  assert(a.z1>a.z0);
  if(i<6){const auto b=cathedral::archStone(2.0,3.0,4.0,side,i+1);
   assert(std::abs(a.x1-b.x0)<1e-12 && std::abs(a.z1-b.z0)<1e-12);}
 }
 const auto safe=cathedral::archStone(2,3,4,1,100,0);
 assert(std::isfinite(safe.x0)&&std::isfinite(safe.z1));
 std::cout<<"v1.10 renderer geometry guards PASS\n";
}
