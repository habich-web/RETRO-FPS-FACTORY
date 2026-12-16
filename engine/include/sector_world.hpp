#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>
namespace sector {
struct V { double x=0,y=0; };
inline V operator+(V a,V b){return {a.x+b.x,a.y+b.y};}
inline V operator-(V a,V b){return {a.x-b.x,a.y-b.y};}
inline V operator*(V a,double s){return {a.x*s,a.y*s};}
inline double dot(V a,V b){return a.x*b.x+a.y*b.y;}
inline double cross(V a,V b){return a.x*b.y-a.y*b.x;}
inline double len2(V a){return dot(a,a);}
inline double clamp01(double t){return std::clamp(t,0.,1.);}
inline double distSeg(V p,V a,V b){V d=b-a;double t=len2(d)>1e-12?clamp01(dot(p-a,d)/len2(d)):0;return std::sqrt(len2(p-(a+d*t)));}
struct Wall { V a,b; int neighbor=-1; double sill=0,lintel=0; int material=0; }; // neighbor >=0 denotes a portal, sill/lintel opening limits
struct Room { std::vector<Wall> walls; double floor=0,ceil=3; double slopeX=0,slopeY=0; bool outdoor=false; int kind=0; V center{};
 double floorAt(V p) const {return floor+slopeX*(p.x-center.x)+slopeY*(p.y-center.y);} };
struct World {std::vector<Room> rooms; V spawn{}; int start=0; V goal{}; int goalRoom=0;};
inline bool pointInside(const Room& r,V p){bool inside=false;for(auto& w:r.walls){V a=w.a,b=w.b;if((a.y>p.y)!=(b.y>p.y)&&p.x<(b.x-a.x)*(p.y-a.y)/(b.y-a.y)+a.x)inside=!inside;}return inside;}
inline bool raySeg(V origin,V direction,V a,V b,double& t,double& u){V edge=b-a;double d=cross(direction,edge);if(std::abs(d)<1e-10)return false;V rel=a-origin;t=cross(rel,edge)/d;u=cross(rel,direction)/d;return t>=-1e-9&&u>=-1e-9&&u<=1+1e-9;}
inline bool portalPass(const World& world,int from,const Wall& wall,V p,double feet,double body){if(wall.neighbor<0||wall.neighbor>=(int)world.rooms.size())return false;const auto& a=world.rooms[from];const auto& b=world.rooms[wall.neighbor];double low=std::max({a.floorAt(p),b.floorAt(p),wall.sill});double high=std::min({a.ceil,b.ceil,wall.lintel>0?wall.lintel:1e6});return high-low>=body&&b.floorAt(p)-feet<=0.38&&feet-b.floorAt(p)<=0.70;}
inline int locate(const World& world,V p,int hint=-1){if(hint>=0&&hint<(int)world.rooms.size()&&pointInside(world.rooms[hint],p))return hint;for(int i=0;i<(int)world.rooms.size();++i)if(pointInside(world.rooms[i],p))return i;return -1;}
inline bool traversable(const World& world,V p,double radius,double feet,double body,int* roomOut=nullptr){int room=locate(world,p);if(room<0)return false;const auto& r=world.rooms[room];if(r.ceil-r.floorAt(p)<body)return false;for(const auto& w:r.walls){if(distSeg(p,w.a,w.b)<radius-1e-7){if(!portalPass(world,room,w,p,feet,body))return false;}}if(roomOut)*roomOut=room;return true;}
inline V moveSlide(const World& world,V from,V delta,double radius,double feet,double body){V p=from;int steps=std::max(1,(int)std::ceil(std::sqrt(len2(delta))/.06));V d=delta*(1./steps);for(int i=0;i<steps;++i){V q=p+d;if(traversable(world,q,radius,feet,body))p=q;else {if(traversable(world,{p.x+d.x,p.y},radius,feet,body))p.x+=d.x;if(traversable(world,{p.x,p.y+d.y},radius,feet,body))p.y+=d.y;}}return p;}
struct Hit {bool hit=false;double distance=0;int room=-1;int wall=-1;V position{};};
inline Hit trace(const World& world,V origin,V dir,double maxDistance,double z,int start=-1){Hit result;int room=locate(world,origin,start);if(room<0)return result;double base=0;V point=origin;for(int hop=0;hop<64;++hop){double best=1e100;int index=-1;V impact{};const auto& r=world.rooms[room];for(int i=0;i<(int)r.walls.size();++i){double t,u;if(raySeg(point,dir,r.walls[i].a,r.walls[i].b,t,u)&&t>1e-6&&t<best){best=t;index=i;impact=point+dir*t;}}if(index<0||base+best>maxDistance)return result;const auto& wall=r.walls[index];if(wall.neighbor>=0&&wall.neighbor<(int)world.rooms.size()){const auto& next=world.rooms[wall.neighbor];double lower=std::max({r.floorAt(impact),next.floorAt(impact),wall.sill});double upper=std::min({r.ceil,next.ceil,wall.lintel>0?wall.lintel:1e6});if(z>=lower+1e-5&&z<=upper-1e-5){base+=best+.0001;point=impact+dir*.0001;room=wall.neighbor;continue;}}return {true,base+best,room,index,impact};}return result;}
inline bool connected(const World& w){if(w.rooms.empty()||w.start<0||w.goalRoom<0||w.start>=(int)w.rooms.size()||w.goalRoom>=(int)w.rooms.size())return false;std::vector<bool> visited(w.rooms.size());std::vector<int> queue{w.start};visited[w.start]=true;for(size_t i=0;i<queue.size();++i){int id=queue[i];if(id==w.goalRoom)return true;for(auto& wall:w.rooms[id].walls){int n=wall.neighbor;if(n>=0&&n<(int)w.rooms.size()&&!visited[n]&&portalPass(w,id,wall,(wall.a+wall.b)*.5,w.rooms[id].floorAt((wall.a+wall.b)*.5),1.45)){visited[n]=true;queue.push_back(n);}}}return false;}
// Normalize shared indoor cathedral apertures before assigning door wall indices.
void boundCathedralPortals(World& world);
World generate(uint32_t seed);
}
