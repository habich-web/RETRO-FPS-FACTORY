#pragma once
#include "sector_game.hpp"
#include <array>
#include <cstdint>
#include <string>
namespace factory {
struct Profile {
 uint32_t masterSeed=0, levelSeed=0;
 std::string title, theme, mission;
 std::array<int,3> rgb{};
 std::array<int,2> weaponDamage{}, weaponCooldownMs{};
 std::array<int,3> enemyHealth{}, enemySpeedPercent{};
 int enemyCount=0, ammoStart=0, ambientHz=0, objectiveKills=0;
};
Profile generate(uint32_t seed);
void apply(sector::Game& game,const Profile& profile);
bool exportGame(const Profile& profile,const std::string& directory);
std::string manifest(const Profile& profile);
bool parseManifest(const std::string& data, Profile& result, std::string* error=nullptr);
bool loadGame(const std::string& directory, Profile& result, std::string* error=nullptr);
}
