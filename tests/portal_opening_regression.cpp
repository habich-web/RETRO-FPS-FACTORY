#include "sector_game.hpp"
#include <cstdio>
#include <iomanip>
#include <sstream>
#include <string>

using namespace sector;
namespace {
constexpr double radius=.22, body=1.65, maxWidth=3.2, maxHeight=3.6;
bool cathedral(const Room& r){return !r.outdoor&&(r.kind==72||r.kind==73);}
// Keep limits independent of the generator: changing production limits must
// not silently weaken the regression contract.
std::string check(const World& w,int room,size_t wall){
 const auto& r=w.rooms[room];const auto& e=r.walls[wall];
 if(e.neighbor<0||e.neighbor>=int(w.rooms.size()))return "missing neighbor";
 const auto& n=w.rooms[e.neighbor];
 const double width=std::sqrt(len2(e.b-e.a));
 if(!std::isfinite(width)||width>maxWidth+1e-8||width<=2*radius)return "oversized or non-walkable width";
 if(!std::isfinite(e.sill)||!std::isfinite(e.lintel)||e.lintel<=0)return "invalid opening bounds";
 int reciprocal=0;
 for(const auto& back:n.walls)if(back.neighbor==room&&len2(back.a-e.b)<1e-12&&len2(back.b-e.a)<1e-12){
  ++reciprocal;if(back.sill!=e.sill||back.lintel!=e.lintel)return "reciprocal bounds differ";
 }
 if(reciprocal!=1)return "missing or duplicate reciprocal opening";
 // The threshold is the maximum of three affine profiles. Its minimum
 // (and thus the tallest opening) can occur at any pairwise intersection,
 // including between the clearance samples or inside the jamb radius inset.
 const double heightsA[]={r.floorAt(e.a),n.floorAt(e.a),e.sill};
 const double heightsB[]={r.floorAt(e.b),n.floorAt(e.b),e.sill};
 std::vector<double> extrema{0.,1.};
 for(int i=0;i<3;++i){
  if(!std::isfinite(heightsA[i])||!std::isfinite(heightsB[i]))return "invalid floor profile";
  for(int j=0;j<i;++j){
   const double deltaA=heightsA[i]-heightsA[j],deltaB=heightsB[i]-heightsB[j];
   if((deltaA<0&&deltaB>0)||(deltaA>0&&deltaB<0))extrema.push_back(deltaA/(deltaA-deltaB));
  }
 }
 for(double t:extrema){
  const V p=e.a+(e.b-e.a)*t;
  if(e.lintel-std::max({r.floorAt(p),n.floorAt(p),e.sill})>maxHeight+1e-8)
   return "oversized opening height";
 }
 const double floor=std::max({r.floorAt(e.a),r.floorAt(e.b),n.floorAt(e.a),n.floorAt(e.b),e.sill});
 if(e.lintel-floor>maxHeight+1e-8)return "oversized opening height";
 const V tangent=(e.b-e.a)*(1/width);
 V normal{-tangent.y,tangent.x};
 const V mid=(e.a+e.b)*.5;
 if(!pointInside(r,mid+normal*.3))normal=normal*-1;
 // Sample the entire usable width, including the radius inset at each jamb.
 // Test both directions; step-up and step-down limits are asymmetric.
 for(int sample=0;sample<=8;++sample){
  const V p=e.a+tangent*(radius+(width-2*radius)*sample/8.);
  const double low=std::max({r.floorAt(p),n.floorAt(p),e.sill});
  if(e.lintel-low>maxHeight+1e-8)return "oversized local opening height";
  if(std::min({r.ceil,n.ceil,e.lintel})-low<body)return "obstructed standing headroom";
  for(int direction:{1,-1}){
   const int owner=direction==1?room:e.neighbor;
   const auto& source=w.rooms[owner];
   const V from=p+normal*(.3*direction),to=p-normal*(.3*direction);
   if(!pointInside(source,from)||!pointInside(w.rooms[direction==1?e.neighbor:room],to))return "invalid clearance approach";
   const double feet=source.floorAt(from);
   for(int step=0;step<=12;++step)
    if(!traversable(w,from+(to-from)*(step/12.),radius,feet,body))return "obstructed walkable clearance";
   if(len2(moveSlide(w,from,to-from,radius,feet,body)-to)>1e-8)return "blocked crossing";
   if(trace(w,from,normal*double(-direction),.6,low+body,owner).hit)return "blocked standing ray";
  }
 }
 return {};
}
std::string signature(const World& w){
 std::ostringstream s;s<<std::setprecision(17)<<w.start<<','<<w.goalRoom<<','<<w.spawn.x<<','<<w.spawn.y<<','<<w.goal.x<<','<<w.goal.y;
 for(const auto& r:w.rooms){
  s<<';'<<r.floor<<','<<r.ceil<<','<<r.slopeX<<','<<r.slopeY<<','<<r.center.x<<','<<r.center.y<<','<<r.kind<<','<<r.outdoor;
  for(const auto& e:r.walls)s<<'|'<<e.a.x<<','<<e.a.y<<','<<e.b.x<<','<<e.b.y<<','<<e.neighbor<<','<<e.sill<<','<<e.lintel<<','<<e.material;
 }
 return s.str();
}
bool audit(const World& w,uint32_t seed,const char* phase,size_t& count){
 for(size_t i=0;i<w.rooms.size();++i)for(size_t j=0;j<w.rooms[i].walls.size();++j){
  const auto& r=w.rooms[i];const auto& e=r.walls[j];
  if(e.neighbor<0)continue;
  if(e.neighbor>=int(w.rooms.size())){std::fprintf(stderr,"seed=%u phase=%s room=%zu wall=%zu invalid neighbor\n",seed,phase,i,j);return false;}
  const auto& n=w.rooms[e.neighbor];
  // Ordinary room seams and outdoor connections intentionally remain full span.
  if(r.outdoor||n.outdoor||(!cathedral(r)&&!cathedral(n)))continue;
  const auto error=check(w,int(i),j);
  if(!error.empty()){
   std::fprintf(stderr,"seed=%u phase=%s room=%zu wall=%zu neighbor=%d: %s\n",seed,phase,i,j,e.neighbor,error.c_str());return false;
  }
  ++count;
 }
 return true;
}
World fixture(){
 World w;w.rooms.resize(2);
 auto& a=w.rooms[0];auto& b=w.rooms[1];a.kind=b.kind=72;a.ceil=b.ceil=14;
 a.walls={{{-2,0},{2,0},1},{{2,0},{2,2}},{{2,2},{-2,2}},{{-2,2},{-2,0}}};
 b.walls={{{2,0},{-2,0},0},{{-2,0},{-2,-2}},{{-2,-2},{2,-2}},{{2,-2},{2,0}}};
 boundCathedralPortals(w);return w;
}
bool detectorControls(){
 auto good=fixture();if(!check(good,0,1).empty()){std::fprintf(stderr,"valid fixture: %s\n",check(good,0,1).c_str());return false;}
 auto wide=fixture();wide.rooms[0].walls[1].a.x=-2;wide.rooms[0].walls[1].b.x=2;
 if(check(wide,0,1)!="oversized or non-walkable width")return false;
 auto tall=fixture();tall.rooms[0].walls[1].lintel=tall.rooms[1].walls[1].lintel=10;
 if(check(tall,0,1)!="oversized opening height")return false;
 auto low=fixture();low.rooms[0].walls[1].lintel=low.rooms[1].walls[1].lintel=1.5;
 if(check(low,0,1)!="obstructed standing headroom")return false;
 // At x=.1 the two floors cross between lateral samples. All original
 // sample positions have legal height, but the actual aperture does not.
 auto sloped=fixture();
 for(auto& r:sloped.rooms){r.center.x=.1;r.walls[1].lintel=3.61;}
 sloped.rooms[0].slopeX=.2;sloped.rooms[1].slopeX=-.2;
 if(check(sloped,0,1)!="oversized opening height"){
  std::fputs("sloped oversize detector control failed\n",stderr);return false;
 }
 auto mismatch=fixture();mismatch.rooms[1].walls[1].lintel-=.1;
 if(check(mismatch,0,1)!="reciprocal bounds differ")return false;
 // A jamb-side obstacle leaves the midpoint clear. The width sweep must find it.
 auto blocked=fixture();blocked.rooms[0].walls.push_back({{-1.30,.1},{-1.30,.5}});
 blocked.rooms[0].walls.push_back({{-1.30,.5},{-1.30,.1}});
 if(check(blocked,0,1)!="obstructed walkable clearance"){std::fprintf(stderr,"blocked fixture: %s\n",check(blocked,0,1).c_str());return false;}
 return true;
}
}
int main(){
 if(!detectorControls()){std::fputs("portal detector controls failed\n",stderr);return 1;}
 size_t generated=0,opened=0;
 // Fixed corpus includes consecutive seeds and high-bit/boundary RNG states.
 std::vector<uint32_t> seeds;for(uint32_t s=0;s<200;++s)seeds.push_back(s);
 for(uint32_t s:{0x12345678u,0x80000000u,0xfffffffeu,0xffffffffu})seeds.push_back(s);
 for(auto seed:seeds){
  const size_t generatedBefore=generated,openedBefore=opened;
  const auto w=generate(seed);
  if(signature(w)!=signature(generate(seed))){std::fprintf(stderr,"seed=%u generation is not deterministic\n",seed);return 1;}
  if(!audit(w,seed,"generated",generated))return 1;
  auto game=newGame(seed),again=newGame(seed);
  for(auto* g:{&game,&again}){for(auto& d:g->doors)d.open=true;updateDoors(*g,1.0);}
  if(signature(game.world)!=signature(again.world)){std::fprintf(stderr,"seed=%u door opening is not deterministic\n",seed);return 1;}
  for(const auto& d:game.doors)if(doorBlocks(game,d)){std::fprintf(stderr,"seed=%u door room=%d wall=%d stayed blocked\n",seed,d.room,d.wall);return 1;}
  if(!audit(game.world,seed,"doors-open",opened))return 1;
  if(generated==generatedBefore||opened==openedBefore){
   std::fprintf(stderr,"seed=%u missing generated or doors-open portal coverage\n",seed);return 1;
  }
 }
 if(!generated||!opened){std::fputs("empty portal coverage\n",stderr);return 1;}
 std::printf("portal openings: %zu seeds, %zu generated and %zu opened directed boundaries; detector controls passed\n",seeds.size(),generated,opened);
}


