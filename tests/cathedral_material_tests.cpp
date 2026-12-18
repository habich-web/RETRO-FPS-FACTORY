#include "cathedral_materials.hpp"
#include "cathedral_lighting.hpp"
#include "cathedral_atmosphere.hpp"
#include <limits>
#include <cstdlib>

static void check(bool value){if(!value)std::abort();}
int main(){
 sector::World tiny;
 tiny.rooms.resize(2);
 tiny.rooms[0].kind=72;
 tiny.rooms[0].walls.push_back({{0,0},{0,0},1});
 tiny.rooms[1].walls.push_back({{0,0},{0,.02},0});
 check(!cathedral::thresholdMasonry(tiny,{},1));
 tiny.rooms[0].walls[0].b={0,.02};
 check(cathedral::thresholdMasonry(tiny,{},1));

 const auto small=cathedral::atmosphere(10,10,8,0);
 const auto large=cathedral::atmosphere(60,80,30,0);
 const auto invalid=cathedral::atmosphere(std::numeric_limits<double>::quiet_NaN(),-1,0,0);
 check(large.end>small.end);
 check(invalid.start>=12.f && invalid.end>=invalid.start+20.f);
 check(cathedral::atmosphere(10,10,8,1).red>small.red);
 check(cathedral::lightFalloff(0,0,0)>cathedral::lightFalloff(6,0,0));
 check(cathedral::lightFalloff(12,0,0)==0.f);
 check(cathedral::lightFalloff(100,0,0)==0.f);
 check(cathedral::lightFalloff(std::numeric_limits<double>::quiet_NaN(),0,0)==0.f);
 check(cathedral::lightFalloff(3,4,0)==cathedral::lightFalloff(-3,-4,0));
 sector::World world;
 world.rooms.resize(3);
 world.rooms[0].kind=72;
 world.rooms[0].walls.push_back({{0,0},{0,2},1});
 world.rooms[1].walls.push_back({{0,2},{0,0},0});
 world.rooms[2].walls.push_back({{4,2},{4,0},1});
 std::vector<sector::Door> doors;
 check(cathedral::thresholdMasonry(world,doors,0));
 check(cathedral::thresholdMasonry(world,doors,1));
 check(!cathedral::thresholdMasonry(world,doors,2)); // No recursive propagation.
 check(!cathedral::thresholdMasonry(world,doors,99));
 world.rooms[1].outdoor=true;
 check(!cathedral::thresholdMasonry(world,doors,1));
 world.rooms[1].outdoor=false;
 world.rooms[0].walls[0].neighbor=-1;
 check(!cathedral::thresholdMasonry(world,doors,1)); // Stale, one-way link.
 world.rooms[1].walls[0].neighbor=-1;
 sector::Door door;door.room=0;door.wall=0;door.otherRoom=1;door.otherWall=0;
 doors.push_back(door);
 check(cathedral::thresholdMasonry(world,doors,1)); // Closed door record.
 sector::Door inner;inner.room=1;inner.otherRoom=2;
 check(cathedral::doorMasonry(world,doors,inner,false)); // Door beyond entrance.
 inner.room=2;inner.otherRoom=2;
 check(!cathedral::doorMasonry(world,doors,inner,false)); // No graph propagation.
 check(cathedral::doorMasonry(world,doors,inner,true)); // Cathedral camera continuity.
 world.rooms[2].outdoor=true;
 check(!cathedral::doorMasonry(world,doors,inner,true));
 world.rooms[2].outdoor=false;
 inner.room=-1;inner.otherRoom=99;
 check(!cathedral::doorMasonry(world,doors,inner,true));
 doors[0].room=1;doors[0].otherRoom=0;
 check(cathedral::thresholdMasonry(world,doors,1)); // Either direction.
 doors[0].otherWall=42;
 check(!cathedral::thresholdMasonry(world,doors,1));
 doors[0].otherWall=0;
 world.rooms[1].walls[0].a.x=8;
 check(!cathedral::thresholdMasonry(world,doors,1)); // Valid indices, wrong geometry.
 world.rooms[1].walls[0].a={0,0};world.rooms[1].walls[0].b={0,0};
 check(!cathedral::thresholdMasonry(world,doors,1)); // Collapsed edge.
 world.rooms[1].walls[0].a.x=std::numeric_limits<double>::quiet_NaN();
 check(!cathedral::thresholdMasonry(world,doors,1));
}
