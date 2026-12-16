#include "portal_stone_mesh.hpp"
#include <cstdlib>
#include <limits>
static void check(bool value){if(!value)std::abort();}
static bool near(double a,double b){return std::abs(a-b)<1e-10;}
int main(){
 std::array<cathedral::PortalStoneVertex,24> mesh;
 for(int side:{-1,1}){
  const double u0=side*2.,u1=side*1.;
  check(cathedral::portalStoneMesh(u0,u1,.76,.88,.4,.6,.02,mesh));
  // The opening edge is unchanged; every outer corner lies above it.
  for(const auto& p:mesh){
   const double edge=.76+(p.u-u0)*(.12/(u1-u0));
   check(p.h>=edge-1e-10);
  }
  check(near(mesh[0].u,u0)&&near(mesh[1].u,u1));
  // Front and back have opposite traversal and identical stone scale.
  for(int i=0;i<4;++i){
   check(near(mesh[i].u,mesh[7-i].u));
   check(near(mesh[i].s,mesh[7-i].s));
  }
  for(int face=0;face<4;++face){
   const int i=8+face*4;
   check(near(mesh[i+1].t-mesh[i].t,.4));
   const double length=std::hypot(mesh[i+3].u-mesh[i].u,mesh[i+3].h-mesh[i].h);
   check(near(mesh[i+3].s-mesh[i].s,2.*length));
   // Every return retains nonzero UV area, even on the narrow joint ends.
   check((mesh[i+3].s-mesh[i].s)*(mesh[i+1].t-mesh[i].t)>0.);
  }
 }
 check(!cathedral::portalStoneMesh(0,0,1,1,0,1,.02,mesh));
 check(!cathedral::portalStoneMesh(0,1,0,1,1,0,.02,mesh));
 check(!cathedral::portalStoneMesh(0,1,0,1,0,1,-.02,mesh));
 check(!cathedral::portalStoneMesh(0,1,0,1,0,1,std::numeric_limits<double>::quiet_NaN(),mesh));
}
