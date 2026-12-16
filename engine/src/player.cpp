#include "player.hpp"
#include <cmath>
#include <algorithm>
void Player::look(double dx,double dy,double sensitivity){
 yaw=std::remainder(yaw+dx*sensitivity,2.0*3.14159265358979323846);
 pitch=std::clamp(pitch-dy*sensitivity,-1.35,1.35);
}
void Player::move(const World& w,double forward,double strafe,double dt){
 dt=std::clamp(dt,0.0,0.05);
 double len=std::hypot(forward,strafe);if(len>1){forward/=len;strafe/=len;}
 const double speed=3.5;
 // Sweep in short steps to prevent tunneling through thin walls during frame spikes.
 const double vx=(std::cos(yaw)*forward-std::sin(yaw)*strafe)*speed*dt;
 const double vy=(std::sin(yaw)*forward+std::cos(yaw)*strafe)*speed*dt;
 const int steps=std::max(1,(int)std::ceil(std::hypot(vx,vy)/0.05));
 for(int i=0;i<steps;++i){
  auto attempt=[&](double nx,double ny){
   if(!w.upperFloor.present())return w.canTraverse(x,y,nx,ny,radius);
   const char from=w.upperFloor.tile(int(std::floor(x)),int(std::floor(y)));
   const char to=w.upperFloor.tile(int(std::floor(nx)),int(std::floor(ny)));
   const bool onStairs=MultiFloor::stair(from),enterStairs=MultiFloor::stair(to);
   if(onUpper||onStairs||enterStairs){
    if(!w.upperFloor.canOccupy(nx,ny,radius))return false;
    if(!w.canOccupy(nx,ny,radius))return false;
    const double a=onStairs?w.upperFloor.surface(x,y):(onUpper?MultiFloor::deck:w.floorHeight(x,y));
    const double b=enterStairs?w.upperFloor.surface(nx,ny):((onUpper||to=='T')?MultiFloor::deck:w.floorHeight(nx,ny));
    if(std::abs(b-a)>.135)return false;
    return true;
   }
   return w.canTraverse(x,y,nx,ny,radius);
  };
  if(attempt(x+vx/steps,y))x+=vx/steps;
  if(attempt(x,y+vy/steps))y+=vy/steps;
  const char tile=w.upperFloor.tile(int(std::floor(x)),int(std::floor(y)));
  if(MultiFloor::stair(tile))onUpper=false;
  else if(tile=='T'&&w.upperFloor.present()&&w.upperFloor.canOccupy(x,y,radius))onUpper=true;
 }
 const char tile=w.upperFloor.tile(int(std::floor(x)),int(std::floor(y)));
 elevation=MultiFloor::stair(tile)?w.upperFloor.surface(x,y):(onUpper?MultiFloor::deck:w.floorHeight(x,y));
}

// E activates the marked stair/lift access at the central bridge.
// This intentionally requires a valid upper landing and a clear lower landing.
bool Player::toggleDeck(const World& w){
 if(!w.upperFloor.present())return false;
 const int ix=int(std::floor(x)),iy=int(std::floor(y));
 if(w.upperFloor.tile(ix,iy)!='T')return false;
 if(!w.canOccupy(x,y,radius)||!w.upperFloor.canOccupy(x,y,radius))return false;
 onUpper=!onUpper;
 elevation=onUpper?MultiFloor::deck:w.floorHeight(x,y);
 return true;
}
