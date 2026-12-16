#pragma once
#include "sector_world.hpp"
#include <vector>
#include <cstdint>
#include <array>
#include <string>
namespace sector {
enum class ActorType { Enemy, Health, Ammo, Key, Switch, Cache, Barrel };
enum class AIState { Patrol, Investigate, Chase, Search, Attack, Retreat };
enum class EnemyKind { Grunt, Runner, Heavy };
enum class MissionKind { Exterminate, EliminateQuota, RecoverIntel, ExploreSecrets, ActivateSwitches };
struct Door {int room=-1, wall=-1, otherRoom=-1, otherWall=-1; bool open=false; V center{}; double openness=0; bool locked=false;};
struct Actor { V position{}; ActorType type=ActorType::Enemy; int health=60; bool active=true; double cooldown=0; EnemyKind kind=EnemyKind::Grunt; double animation=0; int patrolRoom=-1; double alertTimer=0; V lastKnownPlayer{}; double investigateTimer=0; double patrolPhase=0; double attackWindup=0; AIState aiState=AIState::Patrol; double searchTimer=0; double hitReaction=0; };
struct Game { uint32_t seed=0; World world; V player{}; double yaw=0; int health=100, ammo=60, kills=0, pickups=0; double fireCooldown=0; bool lastShotHit=false; int weapon=0; std::array<int,2> weaponAmmo{{60,20}}; double muzzleFlash=0; double damageFlash=0; int keys=0; int secretsFound=0; std::vector<int> discoveredSecrets; bool completed=false; MissionKind missionKind=MissionKind::Exterminate; int missionTarget=0; int intelCollected=0; int switchesActivated=0; int cachesDestroyed=0; double recoil=0; double hazardClock=0; int barrelsExploded=0; double impactFlash=0; double reloadTimer=0; std::array<int,2> magazines{{12,6}}; std::array<int,2> magazineCapacity{{12,6}}; double worldTime=0; std::array<int,2> factoryWeaponDamage{{25,65}},factoryWeaponCooldownMs{{190,480}}; std::array<int,3> factoryEnemySpeedPercent{{100,100,100}},factoryRgb{{120,90,70}}; int factoryAmbientHz=57,factoryEnemyCount=0; uint32_t factorySeed=0; std::string factoryTitle="RETRO FPS",factoryTheme="Industrial",factoryMission="Clear enemies and reach exit"; std::vector<Door> doors; std::vector<Actor> actors; };
Game newGame(uint32_t seed);
void tick(Game& g,double dt);
bool fire(Game& g);
bool reload(Game& g);
void collect(Game& g);
bool useDoor(Game& g,double reach=2.2);
V movePlayer(Game& g,V delta,double radius=.22);
void selectWeapon(Game& g,int weapon);
bool interact(Game& g,double reach=2.2);
bool structurallyConnected(const Game& g);
std::vector<int> navigationPath(const Game& g,int start,int goal,bool includeClosedDoors=false);
void updateDoors(Game& g,double dt);
bool doorBlocks(const Game& g,const Door& d);
bool objectiveSatisfied(const Game& g);
const char* objectiveLabel(const Game& g);
}
