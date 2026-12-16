#pragma once
#include "world.hpp"
#include "player.hpp"
#include "combat.hpp"
void renderScene(const World&,const Player&,const Combat&,int width,int height,bool paused,bool missionVisible=false);


// Architectural visibility diagnostics (F8/F9). No effect on physics or saves.
void setArchitectureDiagnosticMode(int mode);
int architectureDiagnosticMode();
