#pragma once
#include "sector_world.hpp"
#include <cmath>
namespace sector {
// Logical sector Y points toward negative OpenGL Z.
// A world-space forward vector must map to camera-space negative Z.
inline constexpr double pi=3.14159265358979323846;
inline V forwardVector(double yaw){return {std::cos(yaw),std::sin(yaw)};}
inline V rightVector(double yaw){return {std::sin(yaw),-std::cos(yaw)};}
// Single source of truth for WASD; never remap these signs in the SDL loop.
struct MoveKeys {bool forward=false,back=false,left=false,right=false;};
inline V movementVector(double yaw,MoveKeys k){
 V f=forwardVector(yaw),r=rightVector(yaw);V v{};
 if(k.forward)v=v+f;if(k.back)v=v-f;
 if(k.right)v=v+r;if(k.left)v=v-r;
 double magnitude=std::sqrt(len2(v));return magnitude>0?v*(1.0/magnitude):V{};
}
// SDL positive X is screen-right, but sector yaw increases toward camera-left.
// Therefore mouse-right MUST decrease yaw. Keep this sign centralized.
inline double mouseYawDelta(double dx,double sensitivity){return -dx*sensitivity;}
inline double mousePitchDelta(double dy,double sensitivity){return -dy*sensitivity;}
inline double wrappedYaw(double yaw){return std::remainder(yaw,2*pi);}
inline double cameraViewYawDegrees(double yaw){return (pi*0.5-yaw)*180.0/pi;}
}
