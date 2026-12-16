#include "game_factory.hpp"
#include <iostream>
#include <filesystem>
#include <fstream>
#include <cstdlib>
#define CHECK(x) do {if(!(x)){std::cerr<<"FAILED "<<#x<<" line "<<__LINE__<<"\n";return 1;}}while(0)
int main(){namespace fs=std::filesystem;auto dir=fs::temp_directory_path()/"rff_v0130_tests";fs::remove_all(dir);
 for(unsigned seed=1;seed<=200;++seed){auto p=factory::generate(seed);factory::Profile parsed;std::string error;
 CHECK(factory::parseManifest(factory::manifest(p),parsed,&error));CHECK(parsed.masterSeed==p.masterSeed);CHECK(parsed.levelSeed==p.levelSeed);CHECK(parsed.weaponDamage==p.weaponDamage);CHECK(parsed.enemyHealth==p.enemyHealth);
 CHECK(factory::manifest(factory::generate(seed))==factory::manifest(p));
 auto g=sector::newGame(parsed.levelSeed);factory::apply(g,parsed);CHECK(sector::structurallyConnected(g));CHECK(g.doors.size()>=2);CHECK(g.factorySeed==seed);
 }
 auto p=factory::generate(314159);CHECK(factory::exportGame(p,dir.string()));factory::Profile loaded;CHECK(factory::loadGame(dir.string(),loaded));CHECK(factory::manifest(p)==factory::manifest(loaded));
 for(int i=0;i<3;++i){auto f=dir/"assets"/("texture"+std::to_string(i)+".ppm");CHECK(fs::file_size(f)>12000);}
 CHECK(fs::file_size(dir/"assets"/"ambience.wav")>44000);
 CHECK(!factory::parseManifest("format=RFF_GAME_V1\nmaster_seed=oops",loaded));
 CHECK(!factory::loadGame((dir/"missing").string(),loaded));fs::remove_all(dir);std::cout<<"v0.13.0: 200 seeds, parsing, export, assets PASS\n";}
