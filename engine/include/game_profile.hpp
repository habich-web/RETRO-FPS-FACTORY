#pragma once
#include <string>
struct GameProfile {
 std::string faction="drones",objective="eliminate",weaponStyle="pulse",lighting="standard",encounterStyle="skirmish",enemyRoster="balanced",missionModifier="standard";
 int enemyHp=3,enemyDensity=13,enemyDamage=12,rangedDamage=8,palette=0;
 double enemySpeed=.85;
 int pickupDensity=29;
 int surviveSeconds=90;
 static GameProfile load(const std::string& path);
};
