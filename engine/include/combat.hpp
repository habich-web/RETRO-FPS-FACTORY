#pragma once
#include "player.hpp"
#include "game_profile.hpp"
#include <vector>
enum class Awareness { Idle, Investigating, Alert, Retreating };
struct Enemy {double x,y;int hp=3; Awareness awareness=Awareness::Idle; double awarenessTimer=0, lastKnownX=0,lastKnownY=0,retreatTimer=0,retreatNavigationTimer=0,retreatX=0,retreatY=0; double phase=0; double attackCooldown=0; double rangedCooldown=1.0; double deathTime=0; double stagger=0; double navigationTimer=0; double waypointX=0,waypointY=0; double windup=0; double dodgeTimer=0; int strafeDirection=1; int tacticalRole=0; int squadId=0; double tacticTimer=0; double tacticalX=0,tacticalY=0; double tacticalNavigationTimer=0,tacticalWaypointX=0,tacticalWaypointY=0; double lastMoveX=0,lastMoveY=0,stuckSeconds=0,navigationRecovery=0; int navigationFailures=0; int congestionTicks=0; double yieldTimer=0; bool moveRequested=false; double suppression=0, squadReportCooldown=0, flankCommitment=0, roleReassignmentTimer=0;};
struct Combat {
 GameProfile profile;
 std::vector<Enemy> enemies;
 int hits=0,kills=0,shots=0;
 int playerHealth=100;
 double damageFlash=0;
 double weaponFlash=0;
 double weaponKick=0;
 double hitFlash=0;
 int attacksLanded=0;
 int ammo=60, maxAmmo=120, weapon=1;
 int precisionAmmo=0, maxPrecisionAmmo=30;
 bool precisionUnlocked=false;
 int pickupsCollected=0;
 int intelCollected=0;
 double elapsed=0;
 bool objectiveComplete() const;
 struct Pickup {double x,y; bool health; bool active=true; bool intel=false; bool precision=false;};
 std::vector<Pickup> pickups;
 struct Projectile {double x,y,vx,vy; double life=3.0;};
 std::vector<Projectile> projectiles;
 bool fire(const World& world,const Player& player);
 void selectWeapon(int n){if(n>=1&&n<=3 && (n!=3 || precisionUnlocked))weapon=n;}
 bool playerDead() const {return playerHealth<=0;}
 void resetPlayer(){playerHealth=100;damageFlash=0;attacksLanded=0;}
 static Combat populate(const World& world, const Player& player, const GameProfile& profile=GameProfile{});
 bool shoot(const World& world,const Player& player);
 void update(const World& world,const Player& player,double dt);
};
