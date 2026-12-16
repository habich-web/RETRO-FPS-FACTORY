#include "sector_world.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
int main(){int raised=0,portals=0;for(unsigned seed=0;seed<200;++seed){auto w=sector::generate(seed);assert(sector::connected(w));assert(sector::locate(w,w.spawn)>=0);for(size_t i=0;i<w.rooms.size();++i){const auto& r=w.rooms[i];assert(r.ceil-r.floorAt(r.center)>1.45);if(r.floor>.001)++raised;for(auto& wall:r.walls)if(wall.neighbor>=0){++portals;assert(wall.neighbor<(int)w.rooms.size());auto p=(wall.a+wall.b)*.5;const auto& other=w.rooms[wall.neighbor];double low=std::max({r.floorAt(p),other.floorAt(p),wall.sill});double high=std::min({r.ceil,other.ceil,wall.lintel>0?wall.lintel:1e6});assert(high>low);}}}assert(raised>0&&portals>0);std::cout<<"PASS: 200 seeds, raised sectors="<<raised<<", portal edges="<<portals<<"\n";}
