#include "game_profile.hpp"
#include <fstream>
#include <algorithm>
#include <unordered_map>
#include <cctype>
#include <cmath>
GameProfile GameProfile::load(const std::string& path){
 GameProfile p;std::ifstream f(path);if(!f)return p;
 std::unordered_map<std::string,std::string> values;std::string line;
 auto trim=[](std::string s){auto valid=[](unsigned char c){return !std::isspace(c);};auto a=std::find_if(s.begin(),s.end(),valid);auto b=std::find_if(s.rbegin(),s.rend(),valid).base();return a<b?std::string(a,b):std::string{};};
 while(std::getline(f,line)){
  line=trim(line);if(line.empty()||line[0]=='#'||line[0]==';')continue;
  auto eq=line.find('=');if(eq==std::string::npos)continue;
  auto key=trim(line.substr(0,eq)),value=trim(line.substr(eq+1));
  if(!key.empty())values[key]=value;
 }
 auto number=[&](const char* key,int fallback,int low,int high){try{if(values.count(key)){size_t consumed=0;int v=std::stoi(values.at(key),&consumed);if(consumed==values.at(key).size())return std::clamp(v,low,high);}}catch(...){}return fallback;};
 auto str=[&](const char* key,const std::string& fallback){return values.count(key)?values.at(key):fallback;};
 p.encounterStyle=str("encounter_style",p.encounterStyle);
 if(p.encounterStyle!="ambush"&&p.encounterStyle!="patrol"&&p.encounterStyle!="siege"&&p.encounterStyle!="skirmish")p.encounterStyle="skirmish";
 p.enemyRoster=str("enemy_roster",p.enemyRoster);
 if(p.enemyRoster!="balanced"&&p.enemyRoster!="bruisers"&&p.enemyRoster!="skirmishers"&&p.enemyRoster!="guards")p.enemyRoster="balanced";
 p.missionModifier=str("mission_modifier",p.missionModifier);
 if(p.missionModifier!="standard"&&p.missionModifier!="hard_target"&&p.missionModifier!="supply_run")p.missionModifier="standard";
 p.faction=str("faction",p.faction);p.objective=str("objective",p.objective);p.weaponStyle=str("weapon_style",p.weaponStyle);p.lighting=str("lighting",p.lighting);
 p.enemyHp=number("enemy_hp",3,1,20);p.enemyDensity=number("enemy_density",13,4,100);
 p.enemyDamage=number("enemy_damage",12,1,50);p.rangedDamage=number("enemy_ranged_damage",8,1,50);
 p.palette=number("palette",0,0,5);
 p.surviveSeconds=number("survive_seconds",90,15,600);
 try{if(values.count("enemy_speed")){size_t consumed=0;double v=std::stod(values.at("enemy_speed"),&consumed);if(consumed==values.at("enemy_speed").size()&&std::isfinite(v))p.enemySpeed=std::clamp(v,.1,3.0);}}catch(...){}
 auto pickups=str("pickups","standard");p.pickupDensity=pickups=="scarce"?45:pickups=="plentiful"?17:29;
 if(p.missionModifier=="supply_run")p.pickupDensity=std::max(8,p.pickupDensity/2);
 return p;
}
