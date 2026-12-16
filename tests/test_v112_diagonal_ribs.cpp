#include "../engine/src/cathedral_geometry.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
int main(){
 const auto p=cathedral::profile(10.,0.);
 for(int x:{-1,1})for(int y:{-1,1}){
  const auto start=cathedral::diagonalRib(p,x,y,0.);
  const auto end=cathedral::diagonalRib(p,x,y,1.);
  assert(start.u==x && start.v==y);
  assert(end.u==0. && end.v==0.);
  assert(std::abs(start.z-p.spring)<1e-8);
  assert(std::abs(end.z-(p.spring+p.rise))<1e-8);
  double previous=start.z;
  for(int i=1;i<=100;++i){auto point=cathedral::diagonalRib(p,x,y,i/100.);
   assert(std::isfinite(point.z) && point.z>=previous-1e-8);previous=point.z;}
 }
 std::puts("v1.12 diagonal ribs: continuity, endpoints, symmetry, finite elevation PASS");
}
