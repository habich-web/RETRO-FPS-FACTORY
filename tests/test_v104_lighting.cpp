#include "../engine/src/cathedral_lighting.hpp"
#include <cassert>
#include <limits>
#include <iostream>
int main(){
 const float center=cathedral::lightFalloff(0,0,0);
 assert(center>1.4f);
 float previous=center;
 for(int i=1;i<=12;++i){
  const float current=cathedral::lightFalloff(i,0,0);
  assert(current>=0.f && current<=previous);
  previous=current;
 }
 assert(cathedral::lightFalloff(12,0,0)==0.f);
 assert(cathedral::lightFalloff(100,0,0)==0.f);
 assert(cathedral::lightFalloff(std::numeric_limits<double>::infinity(),0,0)==0.f);
 std::cout<<"v1.04 cathedral light falloff: PASS\n";
}
