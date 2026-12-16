#pragma once
#include <array>
#include <cmath>

namespace cathedral {
struct PortalStoneVertex { double u,h,d,s,t; };
// Local portal coordinates keep texture density identical on both orientations.
// Return faces use distance around the section and actual extrusion depth.
inline bool portalStoneMesh(double u0,double u1,double h0,double h1,
                            double d0,double d1,double thickness,
                            std::array<PortalStoneVertex,24>& vertices) noexcept {
 const double du=u1-u0,dh=h1-h0,length=std::hypot(du,dh);
 if(!std::isfinite(length)||!std::isfinite(d0)||!std::isfinite(d1)||
    !std::isfinite(thickness)||length<1e-8||d1<=d0||thickness<=0)return false;
 const double sign=du>=0?1.:-1.;
 const double nu=-dh/length*thickness*sign,nh=du/length*thickness*sign;
 const double u[4]={u0,u1,u1+nu,u0+nu};
 const double h[4]={h0,h1,h1+nh,h0+nh};
 int n=0;
 for(int i=0;i<4;++i)vertices[n++]={u[i],h[i],d0,u[i]*2.,h[i]*2.};
 for(int i=3;i>=0;--i)vertices[n++]={u[i],h[i],d1,u[i]*2.,h[i]*2.};
 double distance=0.;
 for(int i=0;i<4;++i){
  const int j=(i+1)%4;
  const double next=distance+std::hypot(u[j]-u[i],h[j]-h[i]);
  vertices[n++]={u[i],h[i],d0,distance*2.,d0*2.};
  vertices[n++]={u[i],h[i],d1,distance*2.,d1*2.};
  vertices[n++]={u[j],h[j],d1,next*2.,d1*2.};
  vertices[n++]={u[j],h[j],d0,next*2.,d0*2.};
  distance=next;
 }
 return true;
}
}
