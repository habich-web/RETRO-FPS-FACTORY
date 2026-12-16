#include "game_profile.hpp"
#include <cassert>
#include <fstream>
#include <filesystem>
#include <cmath>
int main(){
 auto file=std::filesystem::temp_directory_path()/"rff_profile_092_test.cfg";
 {std::ofstream out(file);out<<" # comment\n encounter_style = patrol \n enemy_hp = 9 \n enemy_density = 999 \n enemy_speed = nan \n palette = 2oops \n pickups = plentiful\n";}
 auto p=GameProfile::load(file.string());
 assert(p.encounterStyle=="patrol"&&p.enemyHp==9&&p.enemyDensity==100);
 assert(std::isfinite(p.enemySpeed)&&p.enemySpeed==.85&&p.palette==0&&p.pickupDensity==17);
 {std::ofstream out(file);out<<"encounter_style = unknown\nenemy_speed = 9.5\nenemy_hp = -4\n";}
 p=GameProfile::load(file.string());
 assert(p.encounterStyle=="skirmish"&&p.enemySpeed==3.0&&p.enemyHp==1);
 std::filesystem::remove(file);
}
