#pragma once
#include "world.hpp"
#include "architecture_collision.hpp"
#include <vector>
#include <cmath>
#include <algorithm>
#include <limits>
// Shared convex solid footprint for the same 0.62-unit chamfers rendered in renderer.cpp.
namespace precision {
struct P {double x,y;};
inline double dot(P a,P b){return a.x*b.x+a.y*b.y;}
inline P sub(P a,P b){return {a.x-b.x,a.y-b.y};}
inline double cross(P a,P b){return a.x*b.y-a.y*b.x;}
inline double distance2(P p,P a,P b){P d=sub(b,a);double t=std::clamp(dot(sub(p,a),d)/std::max(1e-20,dot(d,d)),0.,1.);P v=sub(p,{a.x+t*d.x,a.y+t*d.y});return dot(v,v);}
inline std::vector<P> footprint(const World& w,int x,int y){
 std::vector<P> poly={{double(x),double(y)},{x+1.,double(y)},{x+1.,y+1.},{double(x),y+1.}};
 if(y<0||y>=w.height()||x<0||x>=w.width()||w.rows[y][x]!='#')return poly;
 const bool l=!w.solid(x-1,y),r=!w.solid(x+1,y),t=!w.solid(x,y-1),b=!w.solid(x,y+1);
 // Clip the square by the diagonal faces; the remaining convex polygon is solid.
 struct Cut {double nx,ny,k;bool on;};
 const double q=.62;
 const Cut cuts[]={{1,1,x+y+q,l&&t},{-1,1,-x-1+y+q,r&&t},{1,-1,x-y-1+q,l&&b},{-1,-1,-x-y-2+q,r&&b}};
 for(const auto& cut:cuts){if(!cut.on)continue;
  std::vector<P> out; if(poly.empty())break;
  auto value=[&](P p){return cut.nx*p.x+cut.ny*p.y-cut.k;};
  P a=poly.back();double da=value(a);
  for(P c:poly){double dc=value(c);bool ai=da>=-1e-12,ci=dc>=-1e-12;
   if(ai!=ci){double f=da/(da-dc);out.push_back({a.x+(c.x-a.x)*f,a.y+(c.y-a.y)*f});}
   if(ci)out.push_back(c);
   a=c;da=dc;
  }poly.swap(out);
 }
 return poly;
}
inline bool inside(const std::vector<P>& poly,P p){if(poly.size()<3)return false;
 for(size_t i=0;i<poly.size();++i)if(cross(sub(poly[(i+1)%poly.size()],poly[i]),sub(p,poly[i])) < -1e-10)return false;
 return true;
}
inline bool circlePolygon(const std::vector<P>& poly,P p,double r){if(poly.size()<3)return false;
 if(inside(poly,p))return true;
 for(size_t i=0;i<poly.size();++i)if(distance2(p,poly[i],poly[(i+1)%poly.size()])<r*r-1e-12)return true;
 return false;
}
inline bool rayPolygon(const std::vector<P>& poly,P a,P b){if(poly.size()<3)return false;
 if(inside(poly,a)||inside(poly,b))return true;
 P d=sub(b,a);double enter=0.,leave=1.;
 for(size_t i=0;i<poly.size();++i){P u=poly[i],v=poly[(i+1)%poly.size()];P e=sub(v,u);
  double start=cross(e,sub(a,u)),slope=cross(e,d);
  if(std::abs(slope)<1e-14){if(start < -1e-10)return false;continue;}
  double t=-start/slope;
  if(slope>0)enter=std::max(enter,t);else leave=std::min(leave,t);
  if(enter>leave+1e-10)return false;
 }
 return enter<=1.+1e-10 && leave>=-1e-10;
}
inline bool segmentBox(P a,P b,const ArchitectureBox& box){
 std::vector<P> poly={{box.x0,box.y0},{box.x1,box.y0},{box.x1,box.y1},{box.x0,box.y1}};
 return rayPolygon(poly,a,b);
}
}
