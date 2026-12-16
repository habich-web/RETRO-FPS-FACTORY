#include "sector_world.hpp"
#include <random>
#include <algorithm>
#include <cstdlib>
#include <cstring>
namespace sector {
namespace {
Room polygon(const std::vector<V>& pts,double floor,double ceil,int kind,bool outdoor=false){
 Room r;r.floor=floor;r.ceil=ceil;r.kind=kind;r.outdoor=outdoor;
 for(auto p:pts)r.center=r.center+p*(1./pts.size());
 for(size_t i=0;i<pts.size();++i)r.walls.push_back({pts[i],pts[(i+1)%pts.size()],-1,0,0,(int)((i+kind)%5)});
 return r;
}
void connect(World& w,int a,int ai,int b,int bi){w.rooms[a].walls[ai].neighbor=b;w.rooms[b].walls[bi].neighbor=a;}
int roll(std::mt19937& rng,int lo,int hi){return std::uniform_int_distribution<int>(lo,hi)(rng);}
// Connections initially share complete polygon edges. At a cathedral annex that
// can mean a 15m-wide, 13.5m-high rectangular hole. Split BOTH boundaries before
// newGame assigns door wall indices, so the shoulders are real masonry for
// rendering, movement and raycasts alike. Room footprints and vaults stay intact.
}
void boundCathedralPortals(World& w){
 std::vector<std::vector<std::vector<Wall>>> replacements(w.rooms.size());
 for(size_t i=0;i<w.rooms.size();++i)replacements[i].resize(w.rooms[i].walls.size());
 for(size_t i=0;i<w.rooms.size();++i){
  const auto& room=w.rooms[i];
  for(size_t j=0;j<room.walls.size();++j){
   const Wall edge=room.walls[j];
   if(edge.neighbor<=int(i) || edge.neighbor>=int(w.rooms.size()))continue;
   const auto& other=w.rooms[edge.neighbor];
   const auto cathedral=[](const Room& r){return !r.outdoor&&(r.kind==72||r.kind==73);};
   if(room.outdoor || other.outdoor || (!cathedral(room)&&!cathedral(other)))continue;
   size_t mirror=other.walls.size();
   for(size_t k=0;k<other.walls.size();++k){
    const auto& back=other.walls[k];
    if(back.neighbor==int(i)&&len2(back.a-edge.b)<1e-12&&len2(back.b-edge.a)<1e-12){mirror=k;break;}
   }
   if(mirror==other.walls.size())continue;
   const double span=std::sqrt(len2(edge.b-edge.a));
   if(!std::isfinite(span)||span<1e-6)continue;
   constexpr double maxWidth=3.2,openingHeight=3.6;
   const double inset=std::max(0.0,(span-maxWidth)/(2.0*span));
   const V a=edge.a+(edge.b-edge.a)*inset;
   const V b=edge.b+(edge.a-edge.b)*inset;
   const Wall& back=other.walls[mirror];
   const double sill=std::max(edge.sill,back.sill);
   // The aperture height is measured above the local shared threshold, not
   // its highest endpoint. Otherwise slopes leave an oversized rectangle at
   // the low end. The maximum of two linear floors can have its minimum at
   // their intersection as well as at an endpoint.
   const auto threshold=[&](V p){return std::max({room.floorAt(p),other.floorAt(p),sill});};
   double floor=std::min(threshold(a),threshold(b));
   const double differenceA=room.floorAt(a)-other.floorAt(a);
   const double differenceB=room.floorAt(b)-other.floorAt(b);
   if((differenceA<0&&differenceB>0)||(differenceA>0&&differenceB<0)){
    const double t=differenceA/(differenceA-differenceB);
    floor=std::min(floor,threshold(a+(b-a)*t));
   }
   // Both directions describe one physical aperture. Retain existing low
   // headers, but still close oversized shoulders on low-ceiling routes.
   const double top=std::min({room.ceil,other.ceil,floor+openingHeight,
                            edge.lintel>0?edge.lintel:1e6,
                            back.lintel>0?back.lintel:1e6});
   if(!std::isfinite(top)||!std::isfinite(floor)||top<=floor)continue;
   const auto split=[&](const Wall& original,V start,V end){
    std::vector<Wall> result;
    const auto shoulder=[&](V p,V q){Wall solid=original;solid.a=p;solid.b=q;
     solid.neighbor=-1;solid.sill=solid.lintel=0;return solid;};
    if(inset>1e-8)result.push_back(shoulder(original.a,start));
    Wall portal=original;portal.a=start;portal.b=end;
    portal.sill=sill;portal.lintel=top;
    result.push_back(portal);
    if(inset>1e-8)result.push_back(shoulder(end,original.b));
    return result;
   };
   replacements[i][j]=split(edge,a,b);
   replacements[edge.neighbor][mirror]=split(other.walls[mirror],b,a);
  }
 }
 for(size_t i=0;i<w.rooms.size();++i){
  std::vector<Wall> walls;
  for(size_t j=0;j<w.rooms[i].walls.size();++j){
   const auto& pieces=replacements[i][j];
   if(pieces.empty())walls.push_back(w.rooms[i].walls[j]);
   else walls.insert(walls.end(),pieces.begin(),pieces.end());
  }
  w.rooms[i].walls=std::move(walls);
 }
}
World generate(uint32_t seed){
 std::mt19937 rng(seed);World w;
 // Each sector is an independent non-grid polygon. A long irregular building spine
 // links side chambers and outdoor courtyards through geometrically matching portals.
 const int count=24+roll(rng,0,13);
 double left=0;int previousSpine=-1,previousRight=-1;
 std::vector<int> spine; std::vector<double> edges{0};
 for(int i=0;i<count;++i){
  // Monumental pass: cathedral nave bays are wider than the connecting corridors.
  // Preserve all shared portal endpoints by constructing annexes from actual edges.
  const bool landmark=(i>2 && i<count-3 && i%6==3);
  double width=landmark?14.0+roll(rng,0,4)*.85:7.0+roll(rng,0,5)*.75;
  double right=left+width;
  double bevel=.65+roll(rng,0,4)*.12;
  double bottom=(landmark?-6.0:-3.0)-roll(rng,0,3)*.35;
  double top=(landmark?6.0:3.0)+roll(rng,0,3)*.35;
  std::vector<V> pts={{left,-2},{left+bevel,bottom},{right-bevel,bottom},{right,-2},
                      {right,2},{right-bevel,top},{left+bevel,top},{left,2}};
  // Extra angled facade edge on selected sectors, without changing portal endpoints.
  if(i%3==1)pts.insert(pts.begin()+2,{left+width*.47,bottom-.45});
  // Cathedral-height landmark halls break the corridor-height silhouette.
  // Keep portal wall endpoints unchanged so adjacent rooms stay connected.
  Room r=polygon(pts,0,landmark?15.0+roll(rng,0,4)*.85:4.5+roll(rng,0,6)*.65,landmark?72:i%5);
  if(i%4==2)r.slopeX=.012*(roll(rng,0,2)-1);
  int leftWall=(int)r.walls.size()-1;
  int rightWall=(i%3==1)?4:3;
  int topWall=(i%3==1)?6:5;
  int bottomWall=1;
  int index=(int)w.rooms.size();w.rooms.push_back(r);spine.push_back(index);
  if(previousSpine>=0)connect(w,previousSpine,previousRight,index,leftWall);
  previousSpine=index;previousRight=rightWall;
  // A branch occupies a separate non-overlapping strip outside the main spine.
  if(i>0&&i<count-1&&roll(rng,0,99)<90){
   bool north=false; // South annexes leave space for the northern loop corridor.
   int attach=north?topWall:bottomWall;
   const Wall edge=w.rooms[index].walls[attach];
   V a=edge.a,b=edge.b;
   // Outward polygon is defined from the reverse of the parent wall.
   V outward=north?V{0,1}:V{0,-1};
   double depth=(landmark?8.0:4.5)+roll(rng,0,5)*.7;
   V p0=b,p1=a;
   V p2=p1+outward*(depth*.35)+V{north?.2:-.2,0};
   V p3=p1+outward*depth+V{-.45,0};
   V p4=p0+outward*(depth+.5)+V{.45,0};
   V p5=p0+outward*(depth*.32);
   Room annex=polygon({p0,p1,p2,p3,p4,p5},(i%5==0?.25:0.),((i%6==3)?13.5:4.5+roll(rng,0,7)*.6),(i%6==3?73:(i%4==0?90:6+i)),north&&i%3==0);
   int annexId=(int)w.rooms.size();w.rooms.push_back(annex);connect(w,index,attach,annexId,0);
  }
  left=right;edges.push_back(right);
 }
 // The north bypass creates a true cycle with two connecting shafts.
 std::vector<int> bypass;
 for(int i=0;i<count;++i){
  double x0=edges[i],x1=edges[i+1];
  Room r=polygon({{x0,10},{x1,10},{x1,14},{x0,14}},(i%6==0?.20:0.),4.5,40+i%4,true);
  int id=(int)w.rooms.size();w.rooms.push_back(r);bypass.push_back(id);
  if(i>0)connect(w,bypass[i-1],1,id,3);
 }
 for(int i: {2,count-3}){
  int spineId=spine[i],roofId=bypass[i];
  int wallId=-1;double maxY=-1e10;
  for(int k=0;k<(int)w.rooms[spineId].walls.size();++k){
   const auto& e=w.rooms[spineId].walls[k];
   if(std::abs(e.a.y-e.b.y)<1e-8&&e.a.y>maxY){maxY=e.a.y;wallId=k;}
  }
  if(wallId<0)continue;
  const Wall facade=w.rooms[spineId].walls[wallId];
  auto& roof=w.rooms[roofId];
  const double xlo=std::min(facade.a.x,facade.b.x),xhi=std::max(facade.a.x,facade.b.x);
  roof.walls.erase(roof.walls.begin());
  roof.walls.insert(roof.walls.begin(),{{{edges[i],10},{xlo,10},-1,0,0,0},{{xlo,10},{xhi,10},-1,0,0,0},{{xhi,10},{edges[i+1],10},-1,0,0,0}});
  Room shaft=polygon({facade.b,facade.a,{xhi,10},{xlo,10}},0,4.5,55);
  int shaftId=(int)w.rooms.size();w.rooms.push_back(shaft);
  connect(w,spineId,wallId,shaftId,0);connect(w,shaftId,2,roofId,1);
 }
 boundCathedralPortals(w);
 w.start=0;w.goalRoom=(int)w.rooms.size()-1;
 // Last spine room is always the destination; branches may be appended after it only
 // when this logic is changed, so resolve by spatial containment rather than ordering.
 // Visual QA mode: spawn in the tallest, largest landmark hall by default.
 // Set RFF_NORMAL_SPAWN=1 to restore the original procedural starting point.
 w.spawn=w.rooms[0].center;
 const char* normalSpawn=std::getenv("RFF_NORMAL_SPAWN");
 if(!(normalSpawn && std::strcmp(normalSpawn,"1")==0)){
  int chosen=-1;double best=-1.;
  for(int id:spine){const auto& hall=w.rooms[id];if(hall.kind!=72)continue;
   double area=0.;for(const auto& edge:hall.walls)area+=cross(edge.a,edge.b);
   area=std::abs(area)*.5;
   const double score=area*(hall.ceil-hall.floor);
   if(score>best && traversable(w,hall.center,.25,hall.floorAt(hall.center),1.65)){
    chosen=id;best=score;
   }
  }
  if(chosen>=0)w.spawn=w.rooms[chosen].center;
 }
 w.goal={left-3.,0};w.goalRoom=locate(w,w.goal);
 return w;
}
}
