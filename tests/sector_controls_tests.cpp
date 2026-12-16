#include "sector_controls.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
static void check(bool condition,const char* message){if(!condition){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}}
int main(){
 check(sector::mouseYawDelta(50,.0025)<0,"mouse right turns right");
 check(sector::mouseYawDelta(-50,.0025)>0,"mouse left turns left");
 check(sector::mousePitchDelta(-50,.0025)>0,"mouse up looks up");
 check(sector::mousePitchDelta(50,.0025)<0,"mouse down looks down");
 // Verify the camera's projected forward vector moves toward screen-right for positive SDL mouse X.
 for(int i=0;i<3600;++i){double yaw=(i/10.0)*sector::pi/180.0;
 auto f=sector::forwardVector(yaw),r=sector::rightVector(yaw);
 double newYaw=sector::wrappedYaw(yaw+sector::mouseYawDelta(12,.0025));
 auto newForward=sector::forwardVector(newYaw);
 check(sector::dot(newForward,r)>0,"mouse right must rotate view toward camera screen-right");
 check(sector::dot(sector::forwardVector(sector::wrappedYaw(yaw+sector::mouseYawDelta(-12,.0025))),r)<0,"mouse left must rotate view toward camera screen-left");
 check(std::abs(sector::dot(f,r))<1e-12,"forward/right perpendicular");
 check(std::abs(sector::len2(f)-1.0)<1e-12,"forward unit length");
 check(std::abs(sector::len2(r)-1.0)<1e-12,"right unit length");
 // Verify the actual input mapping, not just the coordinate basis.
 auto wf=sector::movementVector(yaw,{true,false,false,false});
 auto sb=sector::movementVector(yaw,{false,true,false,false});
 auto al=sector::movementVector(yaw,{false,false,true,false});
 auto dr=sector::movementVector(yaw,{false,false,false,true});
 check(sector::len2(wf-f)<1e-20,"W forwards");
 check(sector::len2(sb+f)<1e-20,"S backwards");
 check(sector::len2(al+r)<1e-20,"A left");
 check(sector::len2(dr-r)<1e-20,"D right");
 check(std::abs(sector::len2(sector::movementVector(yaw,{true,false,false,true}))-1)<1e-12,"diagonal normalized");
 // OpenGL world coordinates are (sector.x, height, -sector.y).
 // OpenGL Y rotation: cameraX = cos(theta)*worldX + sin(theta)*worldZ;
 // cameraZ = -sin(theta)*worldX + cos(theta)*worldZ.
 double theta=sector::cameraViewYawDegrees(yaw)*sector::pi/180.0;
 auto cameraX=[&](sector::V v){return std::cos(theta)*v.x-std::sin(theta)*v.y;};
 auto cameraZ=[&](sector::V v){return -std::sin(theta)*v.x-std::cos(theta)*v.y;};
 check(std::abs(cameraX(f))<1e-12&&std::abs(cameraZ(f)+1)<1e-12,"W always moves forward on screen");
 check(std::abs(cameraX(al)+1)<1e-12&&std::abs(cameraZ(al))<1e-12,"A always moves screen left");
 check(std::abs(cameraX(dr)-1)<1e-12&&std::abs(cameraZ(dr))<1e-12,"D always moves screen right");
 check(std::abs(cameraX(r)-1)<1e-12&&std::abs(cameraZ(r))<1e-12,"D always moves screen right");
 }
 std::puts("3600 headings: forward and strafe aligned with camera: passed");
}
