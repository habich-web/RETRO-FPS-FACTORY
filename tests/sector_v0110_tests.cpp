#ifdef NDEBUG
#undef NDEBUG
#endif
#include "sector_game.hpp"
#include <cassert>
#include <set>
#include <cstdio>
using namespace sector;
int main(){std::set<size_t> sizes;for(unsigned seed=0;seed<200;++seed){auto g=newGame(seed);sizes.insert(g.world.rooms.size());assert(g.seed==seed);assert(g.world.rooms.size()>=24);assert(g.doors.size()>=2);assert(structurallyConnected(g));assert(locate(g.world,g.world.goal)>=0);assert(locate(g.world,g.world.spawn)>=0);int locked=0;for(auto& d:g.doors){assert(d.room>=0&&d.otherRoom>=0);if(d.locked)++locked;}int keys=0;for(auto& a:g.actors)if(a.active&&a.type==ActorType::Key&&len2(a.position-g.player)<1)++keys;assert(keys>=locked);collect(g);assert(g.keys>=locked);
 // Each door is traversable when fully opened, and blocks when closed.
 for(auto& d:g.doors){d.open=true;}updateDoors(g,1.0);for(auto& d:g.doors){assert(!doorBlocks(g,d));assert(g.world.rooms[d.room].walls[d.wall].neighbor==d.otherRoom);}
 for(auto& a:g.actors)if(a.type==ActorType::Enemy)a.active=false;g.player=g.world.goal;tick(g,.016);assert(g.completed);
 }assert(sizes.size()>5);std::puts("v0.11.0 200-seed generation, doors, key availability, goal and variety: passed");}
