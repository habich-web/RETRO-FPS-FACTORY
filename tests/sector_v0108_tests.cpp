#ifdef NDEBUG
#undef NDEBUG
#endif
#include "sector_game.hpp"
#include "sector_controls.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
int main(){
 for(unsigned seed=0;seed<200;++seed){auto g=sector::newGame(seed);assert(!g.doors.empty());auto& d=g.doors.front();assert(d.openness==0);g.player=d.center-sector::V{.2,0};g.yaw=0;g.keys=1;assert(sector::useDoor(g));for(int i=0;i<15;++i)sector::tick(g,.05);assert(d.openness>0.99);assert(sector::useDoor(g));g.player=g.world.spawn;for(int i=0;i<15;++i)sector::tick(g,.05);assert(d.openness<.01);assert(g.worldTime>1.4);}
 for(int i=0;i<3600;++i){double yaw=i*sector::pi/1800.;auto f=sector::movementVector(yaw,{true,false,false,false});auto r=sector::movementVector(yaw,{false,false,false,true});auto l=sector::movementVector(yaw,{false,false,true,false});assert(sector::dot(f,sector::forwardVector(yaw))>.999);assert(sector::dot(r,sector::rightVector(yaw))>.999);assert(sector::dot(l,sector::rightVector(yaw))<-.999);assert(sector::mouseYawDelta(5,.002)<0);assert(sector::mousePitchDelta(-5,.002)>0);}
 std::puts("v0.10.8 animated door and actual control mapping tests: passed");
}
