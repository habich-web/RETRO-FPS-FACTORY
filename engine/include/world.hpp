#pragma once
#include <string>
#include "multifloor.hpp"
#include <vector>
struct World {
 std::vector<std::string> rows;
 MultiFloor upperFloor;
 int width() const;
 int height() const;
 bool solid(int x,int y) const;
 // Geometry-aware clearance for a circular player body.
 bool canOccupy(double x,double y,double radius) const;
 // True for a point inside physical wall material (including diagonal chamfers).
 bool solidPoint(double x,double y) const;
 bool clearSegment(double ax,double ay,double bx,double by) const;
 bool canTraverse(double fromX,double fromY,double toX,double toY,double radius) const;
 double floorHeight(double x,double y) const;
 double ceilingHeight(double x,double y) const;
 bool load(const std::string& path);
 static World defaultWorld();
};
