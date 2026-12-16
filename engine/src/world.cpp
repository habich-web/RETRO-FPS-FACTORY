#include "world.hpp"
#include "architecture_collision.hpp"
#include "precision_geometry.hpp"
#include <queue>
#include <fstream>
#include <algorithm>
#include <cmath>
int World::width() const { int n=0;for(auto& r:rows)n=std::max(n,(int)r.size());return n; }
int World::height() const {return (int)rows.size();}
bool World::solid(int x,int y) const {return y<0||y>=height()||x<0||x>=(int)rows[y].size()||(rows[y][x]=='#'||rows[y][x]=='W');}
// v0.9.83: exact convex footprints shared by movement and line traces.
bool World::solidPoint(double px,double py) const {
 if(!std::isfinite(px)||!std::isfinite(py))return true;
 int x=(int)std::floor(px),y=(int)std::floor(py);
 return solid(x,y) && precision::inside(precision::footprint(*this,x,y),{px,py});
}
bool World::clearSegment(double ax,double ay,double bx,double by) const {
 if(!std::isfinite(ax)||!std::isfinite(ay)||!std::isfinite(bx)||!std::isfinite(by))return false;
 const int minX=(int)std::floor(std::min(ax,bx)),maxX=(int)std::floor(std::max(ax,bx));
 const int minY=(int)std::floor(std::min(ay,by)),maxY=(int)std::floor(std::max(ay,by));
 if(minX<0||minY<0||maxX>=width()||maxY>=height())return false;
 for(int y=minY;y<=maxY;++y)for(int x=minX;x<=maxX;++x){
  if(solid(x,y)&&precision::rayPolygon(precision::footprint(*this,x,y),{ax,ay},{bx,by}))return false;
  if(!solid(x,y))for(const auto& box:architectureSolids(*this,x,y))
   if(box.z0<.64 && precision::segmentBox({ax,ay},{bx,by},box))return false;
 }
 return true;
}
bool World::canOccupy(double px,double py,double radius) const {
 if(!std::isfinite(px)||!std::isfinite(py)||!std::isfinite(radius)||radius<=0||radius>=.5)return false;
 int minX=(int)std::floor(px-radius),maxX=(int)std::floor(px+radius);
 int minY=(int)std::floor(py-radius),maxY=(int)std::floor(py+radius);
 for(int y=minY;y<=maxY;++y)for(int x=minX;x<=maxX;++x){
  if(solid(x,y)&&precision::circlePolygon(precision::footprint(*this,x,y),{px,py},radius))return false;
  if(!solid(x,y))for(const auto& box:architectureSolids(*this,x,y))
   if(box.z0<.64&&circleHitsBox(px,py,radius,box))return false;
 }
 return true;
}
bool World::canTraverse(double fromX,double fromY,double toX,double toY,double radius) const {
 if(!canOccupy(toX,toY,radius))return false;
 // A 0.12-unit riser is walkable; discontinuities above this threshold
 // (including unconnected elevated platforms) must block horizontal motion.
 const double stepUp=0.135,stepDown=0.255;
 const double current=floorHeight(fromX,fromY),next=floorHeight(toX,toY);
 if(next-current>stepUp||current-next>stepDown)return false;
 // Floor and ceiling must provide sufficient body clearance at destination.
 if(ceilingHeight(toX,toY)-next<0.64)return false;
 // The entire player disc must have adequate headroom and safe step height.
 for(int k=0;k<8;++k){
  const double a=k*0.7853981633974483;
  const double sx=toX+std::cos(a)*radius,sy=toY+std::sin(a)*radius;
  if(ceilingHeight(sx,sy)-floorHeight(sx,sy)<0.64)return false;
  if(floorHeight(sx,sy)-next>0.135)return false;
 }
 return true;
}
bool World::load(const std::string& path){
 std::ifstream f(path);if(!f)return false;
 std::vector<std::string> next;std::string line;
 while(std::getline(f,line)){if(!line.empty()&&line.back()=='\r')line.pop_back();if(!line.empty())next.push_back(line);}
 if(next.size()<3||next.size()>128)return false;
 const auto n=next[0].size();if(n<3||n>128)return false;
 for(auto& r:next)if(r.size()!=n||r.find_first_not_of("#W .EORrSsC")!=std::string::npos)return false;
 for(size_t x=0;x<n;++x)if(next.front()[x]!='#'||next.back()[x]!='#')return false;
 for(auto& r:next)if(r.front()!='#'||r.back()!='#')return false;
 rows=std::move(next);
 // Optional upper layer: load from a sibling file without changing old maps.
 // Invalid sidecars do not corrupt the legacy ground floor.
 upperFloor=MultiFloor{};
 const auto slash=path.find_last_of("/\\");
 const std::string sibling=(slash==std::string::npos?std::string():path.substr(0,slash+1))+"level_upper.txt";
 upperFloor.load(sibling,width(),height());
 return true;
}
World World::defaultWorld(){return {{"############","#..........#","#..........#","#..###.....#","#..........#","#......#...#","#..........#","############"}};}

// v0.9.71: walkable three-cell ramps/stair runs. Lowercase tiles are
// ascending, uppercase tiles descending; both join flat ground at the ends.
double World::floorHeight(double px,double py) const {
 int x=(int)std::floor(px),y=(int)std::floor(py);
 if(y<0||y>=height()||x<0||x>=(int)rows[y].size())return 0;
 const char c=rows[y][x];const double t=std::clamp(px-x,0.,1.);
 if(c=='r')return .24*t;
 if(c=='R')return .24*(1.-t);
 if(c=='s')return t<.333333?0.:(t<.666667?.12:.24);
 if(c=='S')return t<.333333?.24:(t<.666667?.12:0.);
 if(c=='C')return .24;
 return 0;
}
double World::ceilingHeight(double px,double py) const {
 int x=(int)std::floor(px),y=(int)std::floor(py);
 if(y<0||y>=height()||x<0||x>=(int)rows[y].size())return 1.;
 const char c=rows[y][x];const double t=std::clamp(px-x,0.,1.);
 // Ceiling tilts independently above a sloped floor, preserving headroom.
 if(c=='r'||c=='s')return 1.20+.12*t;
 if(c=='R'||c=='S')return 1.32-.12*t;
 if(c=='C')return 1.32;
 return 1.;
}
