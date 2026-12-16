#include "world.hpp"
#include "architecture_collision.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <queue>
#include <vector>
int main(int argc,char** argv){
 // A room large enough for deterministic fixture placement at (3,3).
 World w;w.rows=std::vector<std::string>(12,std::string(12,'.'));
 for(int i=0;i<12;++i){w.rows[0][i]='#';w.rows[11][i]='#';w.rows[i][0]='#';w.rows[i][11]='#';}
 const auto fixtures=architectureSolids(w,3,3);
 assert(!fixtures.empty());
 bool hit=false;for(const auto& b:fixtures)if(b.z0<.64 && circleHitsBox((b.x0+b.x1)/2,(b.y0+b.y1)/2,.2,b))hit=true;
 assert(hit);assert(!w.canOccupy(3.5,3.5,.2));
 assert(!w.clearSegment(2.5,3.5,4.5,3.5));
 assert(w.canOccupy(3.5,4.5,.2));
 // Rendered overhead lintels should not prevent passage at player feet.
 World door{{"#######","###.###","##...##","###.###","###.###","#######"}};
 assert(door.canOccupy(3.5,2.5,.20));
 assert(door.canTraverse(3.5,2.5,3.5,2.65,.20));
 // All supplied procedural maps: sub-tile player-radius-aware navigation.
 for(int arg=1;arg<argc;++arg){
  World level;assert(level.load(argv[arg]));
  int ex=-1,ey=-1;
  for(int y=0;y<level.height();++y)for(int x=0;x<level.width();++x)
   if(level.rows[y][x]=='E'){ex=x;ey=y;}
  assert(ex>=0);
  constexpr int resolution=4;
  const int width=level.width()*resolution,height=level.height()*resolution;
  auto coord=[](int i){return (i+.5)/double(resolution);};
  const int sx=6,sy=6; // player spawn at (1.625,1.625)
  assert(level.canOccupy(coord(sx),coord(sy),.20));
  std::vector<unsigned char> visited(width*height,0);
  std::queue<int> q; q.push(sy*width+sx);visited[sy*width+sx]=1;
  bool reached=false;
  while(!q.empty()){
   int v=q.front();q.pop();int x=v%width,y=v/width;
   if(x/resolution==ex && y/resolution==ey){reached=true;break;}
   const int dx[4]={1,-1,0,0},dy[4]={0,0,1,-1};
   for(int d=0;d<4;++d){int nx=x+dx[d],ny=y+dy[d];
    if(nx<0||ny<0||nx>=width||ny>=height)continue;
    int ni=ny*width+nx;if(visited[ni])continue;
    if(!level.canTraverse(coord(x),coord(y),coord(nx),coord(ny),.20))continue;
    visited[ni]=1;q.push(ni);
   }
  }
  if(!reached){std::cerr<<"Unreachable with physical player clearance: "<<argv[arg]<<"\n";return 2;}
 }
 std::cout<<"v0.9.84 unified geometry and navigation checks passed\n";
}
