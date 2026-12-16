#include "combat.hpp"
#include <chrono>
#include <iostream>
#include <string>
#include <cstdlib>
int main(int argc,char**argv){
 const int count=argc>1?std::atoi(argv[1]):24;
 const int layout=argc>2?std::atoi(argv[2]):0;
 const int frames=argc>3?std::atoi(argv[3]):600;
 if(count<1||count>256||layout<0||layout>2||frames<1||frames>20000)return 2;
 World w={{"########################", "#......................#", "#......................#", "#......................#", "#......................#", "#......................#", "#......................#", "#......................#", "#......................#", "#......................#", "#......................#", "########################"}};
 if(layout==1){for(int y=2;y<10;++y)if(y!=5)w.rows[y][11]='#';}
 if(layout==2){for(int y=2;y<10;y+=2)for(int x=4;x<21;++x)if(x!=8&&x!=17)w.rows[y][x]='#';}
 Player p;p.x=19.5;p.y=5.5;
 Combat c;
 for(int i=0;i<count;++i){Enemy e;e.x=2.5+(i%8)*0.8;e.y=1.5+((i/8)%9)*0.9;e.squadId=i/4;e.tacticalRole=i%4;e.awareness=Awareness::Alert;e.awarenessTimer=100;e.lastKnownX=p.x;e.lastKnownY=p.y;c.enemies.push_back(e);}
 auto start=std::chrono::steady_clock::now();
 for(int frame=0;frame<frames;++frame)c.update(w,p,1.0/60.0);
 auto end=std::chrono::steady_clock::now();
 std::cout<<"enemies="<<count<<" layout="<<layout<<" frames="<<frames<<" milliseconds="<<std::chrono::duration<double,std::milli>(end-start).count()<<"\n";
 return 0;
}
