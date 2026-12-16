#include "game_factory.hpp"
#include <random>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <cmath>
#include <algorithm>
#include <map>
#include <limits>
namespace factory {
namespace {
uint32_t mix(uint32_t x){x+=0x9e3779b9u;x=(x^(x>>16))*0x85ebca6bu;x=(x^(x>>13))*0xc2b2ae35u;return x^(x>>16);}
const char* themes[]={"Crypt","Orbital","Industrial","Subterranean","Arcane","Fortress","Biohazard","Neon"};
const char* first[]={"IRON","VOID","CRYPT","NOVA","SHADOW","RIFT","PHANTOM","STORM"};
const char* last[]={"SIEGE","DESCENT","BREACH","ASSAULT","PROTOCOL","RECKONING","FRONTIER","LABYRINTH"};
const char* missions[]={"Exterminate all enemies and extract","Eliminate the target quota and extract","Recover intelligence keys and extract","Discover hidden rooms and extract","Activate control switches and extract"};
void write16(std::ofstream& f,uint16_t v){for(int i=0;i<2;++i)f.put(char((v>>(i*8))&255));}
void write32(std::ofstream& f,uint32_t v){for(int i=0;i<4;++i)f.put(char((v>>(i*8))&255));}
}
Profile generate(uint32_t seed){
 Profile p;p.masterSeed=seed;p.levelSeed=mix(seed^0x4d3b21a7u);std::mt19937 rng(mix(seed));
 auto pick=[&](int n){return int(rng()%uint32_t(n));};
 p.title=std::string(first[pick(8)])+" "+last[pick(8)];p.theme=themes[pick(8)];p.mission=missions[pick(5)];
 p.rgb={55+pick(155),55+pick(155),55+pick(155)};
 p.weaponDamage={18+pick(24),45+pick(46)};p.weaponCooldownMs={130+pick(130),330+pick(330)};
 for(int i=0;i<3;++i){p.enemyHealth[i]=25+pick(95);p.enemySpeedPercent[i]=70+pick(100);}
 p.ammoStart=40+pick(65);p.ambientHz=35+pick(160);p.objectiveKills=0;
 return p;
}
void apply(sector::Game& game,const Profile& p){
 game.ammo=p.ammoStart;game.weaponAmmo={p.ammoStart,std::max(8,p.ammoStart/3)};
 int enemies=0;
 for(auto& a:game.actors)if(a.type==sector::ActorType::Enemy){int kind=int(a.kind);a.health=p.enemyHealth[kind];++enemies;}
 game.factoryWeaponDamage=p.weaponDamage;game.factoryWeaponCooldownMs=p.weaponCooldownMs;
 game.factoryEnemySpeedPercent=p.enemySpeedPercent;game.factoryAmbientHz=p.ambientHz;
 game.factoryTitle=p.title;game.factoryTheme=p.theme;game.factoryMission=p.mission;
 game.factoryRgb=p.rgb;game.factorySeed=p.masterSeed;
 game.factoryEnemyCount=enemies;
 // Gameplay objectives are selected by the persisted mission string, not the runtime seed.
 if(p.mission==missions[1]){game.missionKind=sector::MissionKind::EliminateQuota;game.missionTarget=std::max(1,(enemies+1)/2);}
 else if(p.mission==missions[2]){game.missionKind=sector::MissionKind::RecoverIntel;game.missionTarget=2;
   // Guarantee reachable collectibles without consuming door keys.
   for(int i=0;i<2;++i)game.actors.push_back({game.world.spawn,sector::ActorType::Key,1,true,0});}
 else if(p.mission==missions[3]){game.missionKind=sector::MissionKind::ExploreSecrets;game.missionTarget=1;
   bool secret=false;for(const auto& room:game.world.rooms)if(room.kind==90)secret=true;
   if(!secret){game.missionKind=sector::MissionKind::EliminateQuota;game.missionTarget=std::max(1,(enemies+1)/2);}}
 else if(p.mission==missions[4]){game.missionKind=sector::MissionKind::ActivateSwitches;game.missionTarget=1;}
 else game.missionKind=sector::MissionKind::Exterminate;
}
std::string manifest(const Profile& p){std::ostringstream o;
 o<<"format=RFF_GAME_V1\nmaster_seed="<<p.masterSeed<<"\nlevel_seed="<<p.levelSeed<<"\ntitle="<<p.title<<"\ntheme="<<p.theme<<"\nmission="<<p.mission<<"\n";
 o<<"palette="<<p.rgb[0]<<","<<p.rgb[1]<<","<<p.rgb[2]<<"\n";
 for(int i=0;i<2;++i)o<<"weapon"<<i<<"_damage="<<p.weaponDamage[i]<<"\nweapon"<<i<<"_cooldown_ms="<<p.weaponCooldownMs[i]<<"\n";
 for(int i=0;i<3;++i)o<<"enemy"<<i<<"_health="<<p.enemyHealth[i]<<"\nenemy"<<i<<"_speed_percent="<<p.enemySpeedPercent[i]<<"\n";
 o<<"starting_ammo="<<p.ammoStart<<"\nambient_hz="<<p.ambientHz<<"\n";return o.str();}
bool exportGame(const Profile& p,const std::string& directory){
 namespace fs=std::filesystem;std::error_code ec;fs::create_directories(fs::path(directory)/"assets",ec);if(ec)return false;
 {std::ofstream f(fs::path(directory)/"game.rff",std::ios::binary);if(!f)return false;f<<manifest(p);if(!f)return false;}
 // Portable RGB textures generated from the profile; loadable by any standard PPM reader.
 for(int t=0;t<3;++t){std::ofstream f(fs::path(directory)/"assets"/("texture"+std::to_string(t)+".ppm"),std::ios::binary);if(!f)return false;
 f<<"P6\n64 64\n255\n";uint32_t n=mix(p.masterSeed+uint32_t(t));
 for(int y=0;y<64;++y)for(int x=0;x<64;++x){n=mix(n+uint32_t(x+64*y));int seam=(t==0?(x%16==0||y%16==0):t==1?((x+y)%19==0):(x%8==0));for(int c=0;c<3;++c){int value=std::clamp(p.rgb[c]+int(n>>((c*7)%24)%39)-19-(seam?38:0),0,255);f.put(char(value));}}if(!f)return false;}
 // 16-bit mono PCM procedural ambience, self-contained, no codecs.
 std::ofstream f(fs::path(directory)/"assets"/"ambience.wav",std::ios::binary);if(!f)return false;
 const uint32_t samples=22050*2,bytes=samples*2;f.write("RIFF",4);write32(f,36+bytes);f.write("WAVEfmt ",8);write32(f,16);write16(f,1);write16(f,1);write32(f,22050);write32(f,44100);write16(f,2);write16(f,16);f.write("data",4);write32(f,bytes);
 for(uint32_t i=0;i<samples;++i){double t=double(i)/22050;double fade=.65+.35*std::sin(3.141592653589793*t/2);int16_t s=int16_t(2200*fade*(std::sin(6.28318530718*p.ambientHz*t)+.25*std::sin(6.28318530718*(p.ambientHz*1.501)*t)));write16(f,uint16_t(s));}
 return bool(f);
}
}

namespace factory {
bool parseManifest(const std::string& data,Profile& result,std::string* error){
 auto fail=[&](const std::string& message){if(error)*error=message;return false;};
 std::map<std::string,std::string> fields;std::istringstream in(data);std::string line;
 while(std::getline(in,line)){if(!line.empty()&&line.back()=='\r')line.pop_back();if(line.empty())continue;
 auto eq=line.find('=');if(eq==std::string::npos||eq==0)return fail("invalid manifest line");
 auto key=line.substr(0,eq);if(!fields.emplace(key,line.substr(eq+1)).second)return fail("duplicate field: "+key);
 }
 if(fields["format"]!="RFF_GAME_V1")return fail("unsupported format");
 auto num=[&](const std::string& key,uint32_t& value)->bool{auto it=fields.find(key);if(it==fields.end()||it->second.empty())return false;
 try{size_t n=0;unsigned long long v=std::stoull(it->second,&n,10);if(n!=it->second.size()||v>std::numeric_limits<uint32_t>::max())return false;value=uint32_t(v);return true;}catch(...){return false;}};
 Profile p;uint32_t n=0;
 if(!num("master_seed",p.masterSeed)||!num("level_seed",p.levelSeed))return fail("invalid seed");
 for(auto key:{"title","theme","mission"})if(fields[key].empty()||fields[key].size()>160)return fail(std::string("invalid ")+key);
 p.title=fields["title"];p.theme=fields["theme"];p.mission=fields["mission"];
 {std::istringstream pal(fields["palette"]);char c1=0,c2=0;int r=-1,g=-1,b=-1;pal>>r>>c1>>g>>c2>>b;
 if(!pal||c1!=','||c2!=','||r<0||g<0||b<0||r>255||g>255||b>255)return fail("invalid palette");p.rgb={r,g,b};}
 for(int i=0;i<2;++i){if(!num("weapon"+std::to_string(i)+"_damage",n)||n<1||n>1000)return fail("invalid weapon damage");p.weaponDamage[i]=int(n);
 if(!num("weapon"+std::to_string(i)+"_cooldown_ms",n)||n<50||n>10000)return fail("invalid weapon cooldown");p.weaponCooldownMs[i]=int(n);}
 for(int i=0;i<3;++i){if(!num("enemy"+std::to_string(i)+"_health",n)||n<1||n>10000)return fail("invalid enemy health");p.enemyHealth[i]=int(n);
 if(!num("enemy"+std::to_string(i)+"_speed_percent",n)||n<1||n>500)return fail("invalid enemy speed");p.enemySpeedPercent[i]=int(n);}
 if(!num("starting_ammo",n)||n>10000)return fail("invalid ammo");p.ammoStart=int(n);
 if(!num("ambient_hz",n)||n<10||n>2000)return fail("invalid ambience");p.ambientHz=int(n);
 result=p;return true;
}
bool loadGame(const std::string& directory,Profile& result,std::string* error){
 std::ifstream f(std::filesystem::path(directory)/"game.rff",std::ios::binary);
 if(!f){if(error)*error="game.rff not found";return false;}
 std::string contents((std::istreambuf_iterator<char>(f)),{});if(contents.size()>16384){if(error)*error="manifest too large";return false;}
 return parseManifest(contents,result,error);
}
}
