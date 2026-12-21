#pragma once
#include "sector_game.hpp"
#include <cmath>

namespace cathedral {
// Material continuity is one hop only, across a real shared edge. Closed
// doors may clear neighbor indices; their paired wall records remain valid.
inline bool thresholdMasonry(const sector::World& world,
                             const std::vector<sector::Door>& doors, size_t index){
 if(index>=world.rooms.size() || world.rooms[index].outdoor)return false;
 const auto& room=world.rooms[index];
 const auto stone=[](const sector::Room& r){return !r.outdoor && r.kind>=72 && r.kind<=79;};
 if(stone(room))return true;
 const auto close=[](sector::V a,sector::V b){
  return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(b.x)&&std::isfinite(b.y)&&
         sector::len2(a-b)<=.04*.04;
 };
 const auto shared=[&](const auto& a,const auto& b){
  const double length2=sector::len2(a.b-a.a);
  const double otherLength2=sector::len2(b.b-b.a);
  return std::isfinite(length2)&&length2>1e-8 &&
   std::isfinite(otherLength2)&&otherLength2>1e-8 &&
   ((close(a.a,b.a)&&close(a.b,b.b))||(close(a.a,b.b)&&close(a.b,b.a)));
 };
 for(const auto& edge:room.walls){
  if(edge.neighbor<0 || size_t(edge.neighbor)>=world.rooms.size())continue;
  const auto& other=world.rooms[size_t(edge.neighbor)];
  if(!stone(other))continue;
  for(const auto& back:other.walls)
   if(back.neighbor==int(index) && shared(edge,back))return true;
 }
 for(const auto& door:doors){
  int near=-1,far=-1,other=-1;
  if(door.room==int(index)){near=door.wall;far=door.otherWall;other=door.otherRoom;}
  else if(door.otherRoom==int(index)){near=door.otherWall;far=door.wall;other=door.room;}
  if(other<0 || size_t(other)>=world.rooms.size() || near<0 || far<0 ||
     size_t(near)>=room.walls.size())continue;
  const auto& neighbor=world.rooms[size_t(other)];
  if(!stone(neighbor)||size_t(far)>=neighbor.walls.size())continue;
  if(shared(room.walls[size_t(near)],neighbor.walls[size_t(far)]))return true;
 }
 return false;
}

// Door leaves are visible surfaces too: use the same view/entrance policy
// as the surrounding floor and wall, including doors inside an entrance room.
inline bool doorMasonry(const sector::World& world,
                        const std::vector<sector::Door>& doors,
                        const sector::Door& door, bool cathedralView){
 const auto stoneSide=[&](int index){
  return index>=0 && size_t(index)<world.rooms.size() &&
         !world.rooms[size_t(index)].outdoor &&
         (cathedralView || thresholdMasonry(world,doors,size_t(index)));
 };
 return stoneSide(door.room) || stoneSide(door.otherRoom);
}
}
