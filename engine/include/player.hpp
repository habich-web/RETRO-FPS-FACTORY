#pragma once
#include "world.hpp"
struct Player {
 double x=2.5,y=2.5,yaw=0,pitch=0;
 double radius=0.20;
 double elevation=0.0;
 bool onUpper=false;
 bool toggleDeck(const World& w);
 void look(double dx,double dy,double sensitivity=0.0025);
 void move(const World& w,double forward,double strafe,double dt);
};
