#include "combat.hpp"
#include <cassert>
#include <cmath>
int main(){
 for(int layout=0;layout<3;++layout){
  World w={{"################", "#..............#", "#..............#", "#..............#", "#..............#", "#..............#", "################"}};
  if(layout==1)for(int y=1;y<6;++y)if(y!=3)w.rows[y][8]='#';
  if(layout==2)for(int x=3;x<13;++x)if(x!=7)w.rows[3][x]='#';
  Player p;p.x=12.5;p.y=4.5;
  Combat c;
  for(int i=0;i<12;++i){Enemy e;e.x=2.5+(i%4);e.y=1.5+(i/4);e.squadId=i/4;e.tacticalRole=i%4;e.awareness=Awareness::Alert;e.awarenessTimer=30;e.lastKnownX=p.x;e.lastKnownY=p.y;e.suppression=(i%3==0)?0.9:0;c.enemies.push_back(e);}
  for(int f=0;f<180;++f)c.update(w,p,1.0/60.0);
  assert(c.enemies.size()<=12);
  for(const auto&e:c.enemies){assert(std::isfinite(e.x)&&std::isfinite(e.y));assert(std::isfinite(e.suppression));assert(e.suppression>=0);assert(e.tacticalRole>=0&&e.tacticalRole<=3);}
 }
}
