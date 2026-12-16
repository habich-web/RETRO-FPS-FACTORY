#include "game_factory.hpp"
#include <iostream>
#include <random>
#include <cstdlib>
#include <string>
#include <filesystem>
#include <fstream>
int main(int argc,char** argv){uint32_t seed=std::random_device{}();std::string out="generated_games";std::string runtime;bool showcase=false;
 for(int i=1;i<argc;++i){std::string arg=argv[i];if(arg=="--showcase")showcase=true;else if(arg=="--seed"&&i+1<argc)seed=uint32_t(std::strtoul(argv[++i],nullptr,10));else if(arg=="--out"&&i+1<argc)out=argv[++i];else if(arg=="--runtime"&&i+1<argc)runtime=argv[++i];}
 if(showcase)seed=0x52494654u; // stable benchmark seed; ordinary generation is unchanged
 auto profile=factory::generate(seed);
 if(showcase){
  profile.title="RIFT ASSAULT";profile.theme="Fortress";
  profile.mission="Exterminate all enemies and extract";
  profile.rgb={178,105,65};profile.weaponDamage={36,78};
  profile.weaponCooldownMs={170,410};profile.enemyHealth={80,110,155};
  profile.enemySpeedPercent={90,105,75};profile.ammoStart=90;profile.ambientHz=64;
 }
 out+="/game_"+std::to_string(seed);
 if(!factory::exportGame(profile,out)){std::cerr<<"Export failed: "<<out<<"\n";return 2;}
 namespace fs=std::filesystem;
 if(showcase){std::ofstream f(fs::path(out)/"SHOWCASE_README.txt");
  f<<"RIFT ASSAULT: deterministic factory-generated benchmark, NOT a screenshot recreation.\n"
   <<"Visual reference fidelity and Windows playability NOT VERIFIED.\n"
   <<"Benchmark seed: "<<seed<<"\n";}
 if(!runtime.empty()){
  fs::path source(runtime);if(!fs::is_regular_file(source)){std::cerr<<"Runtime not found: "<<runtime<<"\n";return 3;}
  fs::path dest=fs::path(out)/source.filename();std::error_code ec;fs::copy_file(source,dest,fs::copy_options::overwrite_existing,ec);if(ec){std::cerr<<ec.message()<<"\n";return 4;}
  // Windows SDL runtime needs SDL3.dll beside the executable.
  for(auto dll:{"SDL3.dll"}){auto from=source.parent_path()/dll;if(fs::exists(from))fs::copy_file(from,fs::path(out)/dll,fs::copy_options::overwrite_existing,ec);}
  {std::ofstream f(fs::path(out)/"PLAY_GAME.bat");f<<"@echo off\ncd /d \"%~dp0\"\n\"%~dp0"<<source.filename().string()<<"\" --game \"%~dp0\"\n";}
  {std::ofstream f(fs::path(out)/"play_game.sh");f<<"#!/bin/sh\ncd \"$(dirname \"$0\")\"\nexec ./"<<source.filename().string()<<" --game .\n";}
 }
 std::cout<<profile.title<<" ["<<profile.theme<<"] seed="<<seed<<" level="<<profile.levelSeed<<" exported="<<out<<"\n";return 0;}
