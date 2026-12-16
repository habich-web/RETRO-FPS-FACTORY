#pragma once
#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>
#include <vector>
// v0.9.88: opt-in second occupancy layer, independent of legacy floor map.
// Coordinates are tile aligned. '#' is wall, '.' is walkable deck, 'A' is an atrium void.
// 'T' is a stair connection marker; 'B' is an open balcony deck.
struct MultiFloor {
 std::vector<std::string> upper;
 static constexpr double deck=1.60;
 bool load(const std::string& filename,int width,int height){
  std::ifstream file(filename);if(!file)return false;
  std::vector<std::string> candidate;std::string row;
  while(std::getline(file,row)){
   if(!row.empty()&&row.back()=='\r')row.pop_back();
   if(row.empty()||row.size()!=static_cast<size_t>(width)||row.find_first_not_of("#.ATB123456")!=std::string::npos)return false;
   candidate.push_back(row);
  }
  if(candidate.size()!=static_cast<size_t>(height))return false;
  for(int x=0;x<width;++x)if(candidate.front()[x]!='#'||candidate.back()[x]!='#')return false;
  for(auto& r:candidate)if(r.front()!='#'||r.back()!='#')return false;
  upper=std::move(candidate);return true;
 }
 static bool stair(char t){return t>='1'&&t<='6';}
 double surface(double x,double y) const {
  int ix=int(std::floor(x)),iy=int(std::floor(y));char t=tile(ix,iy);
  if(stair(t))return deck*(double(t-'1')+std::clamp(x-ix,0.,1.))/6.;
  return deck;
 }
 bool present() const {return !upper.empty();}
 char tile(int x,int y) const {
  if(y<0||y>=static_cast<int>(upper.size())||x<0||x>=static_cast<int>(upper[y].size()))return '#';
  return upper[y][x];
 }
 bool walkable(int x,int y) const {char t=tile(x,y);return t=='.'||t=='T'||t=='B'||(t>='1'&&t<='6');}
 bool canOccupy(double x,double y,double radius) const {
  if(!present()||!std::isfinite(x)||!std::isfinite(y)||radius<=0||radius>=.5)return false;
  for(int iy=static_cast<int>(std::floor(y-radius));iy<=static_cast<int>(std::floor(y+radius));++iy)
   for(int ix=static_cast<int>(std::floor(x-radius));ix<=static_cast<int>(std::floor(x+radius));++ix){
    if(walkable(ix,iy))continue;
    double cx=std::clamp(x,double(ix),double(ix+1)),cy=std::clamp(y,double(iy),double(iy+1));
    if((x-cx)*(x-cx)+(y-cy)*(y-cy)<radius*radius)return false;
   }
  return true;
 }
 bool clearSegment(double ax,double ay,double bx,double by) const {
  if(!present()||!std::isfinite(ax)||!std::isfinite(ay)||!std::isfinite(bx)||!std::isfinite(by))return false;
  const int count=std::max(1,int(std::ceil(std::hypot(bx-ax,by-ay)/.04)));
  for(int i=0;i<=count;++i){double t=double(i)/count;
   if(!walkable(int(std::floor(ax+(bx-ax)*t)),int(std::floor(ay+(by-ay)*t))))return false;
  }
  return true;
 }
};
