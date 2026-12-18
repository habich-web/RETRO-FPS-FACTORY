#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>
#include "world.hpp"
#include "player.hpp"
#include "combat.hpp"
#include "game_profile.hpp"
#include "renderer.hpp"
#include <cstdio>
#include <algorithm>
#include <string>
#include <cmath>
#include <filesystem>
#include <cstdlib>
#include <fstream>
#include <chrono>
#include "game_audio.hpp"

static std::string bundledMap(const char* argv0) {
 const auto executable=std::filesystem::absolute(argv0).parent_path();
 for(const auto& p : {executable/"games"/"default"/"level.txt",std::filesystem::current_path()/"games"/"default"/"level.txt"})
  if(std::filesystem::exists(p))return p.string();
 return {};
}
int main(int argc,char** argv){
 bool smoke=false;
 std::string explicitMap;
 for(int i=1;i<argc;++i){
  std::string a=argv[i];
  if(a=="--smoke-test")smoke=true;
  else if(a=="--map"&&i+1<argc)explicitMap=argv[++i];
  else if(a=="--help"){
   std::puts("retro_fps [--smoke-test] [--map path] [--help]");return 0;
  }else{std::fprintf(stderr,"Unknown argument: %s\n",a.c_str());return 64;}
 }
 std::ofstream log("retro_fps_startup.log",std::ios::app);
 log<<"Starting Retro FPS Factory 0.9.6\n";

 std::filesystem::current_path(std::filesystem::absolute(argv[0]).parent_path());
 if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS)){std::fprintf(stderr,"SDL_Init: %s\n",SDL_GetError());return 1;}
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);
 SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);
 SDL_Window* win=SDL_CreateWindow("Retro FPS Factory v0.9.6",1280,720,SDL_WINDOW_OPENGL|SDL_WINDOW_RESIZABLE|SDL_WINDOW_HIDDEN);
 if(!win){std::fprintf(stderr,"Window: %s\n",SDL_GetError());SDL_Quit();return 2;}
 SDL_GLContext ctx=SDL_GL_CreateContext(win);
 if(!ctx){std::fprintf(stderr,"GL: %s\n",SDL_GetError());SDL_DestroyWindow(win);SDL_Quit();return 3;}
 if(!SDL_GL_SetSwapInterval(1)){
  // Unsupported swap interval is not fatal; keep the renderer functional.
  std::fprintf(stderr,"INFO: VSync unsupported; running without synchronized swaps.\n");
  SDL_GL_SetSwapInterval(0);
 }
 auto glInfo=[](GLenum key){const auto* value=glGetString(key);return value?reinterpret_cast<const char*>(value):"unknown";};
 int swapInterval=0;const bool swapKnown=SDL_GL_GetSwapInterval(&swapInterval);
 int pixelWidth=0,pixelHeight=0;SDL_GetWindowSizeInPixels(win,&pixelWidth,&pixelHeight);
 log<<"OpenGL vendor="<<glInfo(GL_VENDOR)<<" renderer="<<glInfo(GL_RENDERER)<<" version="<<glInfo(GL_VERSION)<<" pixels="<<pixelWidth<<"x"<<pixelHeight<<" swap_interval="<<(swapKnown?std::to_string(swapInterval):"unknown")<<"\n";
 log.flush();
 World world=World::defaultWorld();
 const std::string map=!explicitMap.empty()?explicitMap:bundledMap(argv[0]);
 if(!map.empty()&&!world.load(map))std::fprintf(stderr,"Invalid map %s; using built-in map\n",map.c_str());
 Player player;
 if(world.solid((int)player.x,(int)player.y)){
  bool found=false;for(int y=1;y<world.height()-1&&!found;++y)for(int x=1;x<world.width()-1;++x)
   if(!world.solid(x,y)){player.x=x+.5;player.y=y+.5;found=true;break;}
 }
 const std::filesystem::path profilePath=std::filesystem::path(map).parent_path()/"profile.cfg";
 GameProfile profile=GameProfile::load(profilePath.string());
 Combat combat=Combat::populate(world,player,profile);
 // Initialize audio separately so a failing Windows endpoint cannot prevent gameplay.
 const char* audioOptOut=std::getenv("RETRO_FPS_DISABLE_AUDIO");
 bool audioInitialized=!(audioOptOut && std::string(audioOptOut)=="1") && SDL_InitSubSystem(SDL_INIT_AUDIO);
 if(!audioInitialized)std::fprintf(stderr,"Audio unavailable: %s\n",SDL_GetError());
 GameAudio audio; if(audioInitialized)audio.load("assets/generated");
 log<<"Audio ready="<<audio.ready()<<"; diagnostics in retro_fps_audio.log\n";
 int lastHits=0,lastPickups=0,lastAttacks=0,lastKills=0;
 if(smoke){
  int w=0,h=0;SDL_GetWindowSizeInPixels(win,&w,&h);
  renderScene(world,player,combat,w,h,false);
  GLenum glerr=glGetError();
  bool ok=w>0&&h>0&&glerr==GL_NO_ERROR&&!combat.enemies.empty();
  log<<"Smoke result "<<(ok?"PASS":"FAIL")<<" GL error="<<glerr<<" enemies="<<combat.enemies.size()<<"\n";
  std::printf("SMOKE_TEST_%s GL_ERROR=%u ENEMIES=%zu\n",ok?"PASS":"FAIL",unsigned(glerr),combat.enemies.size());
  audio.shutdown();SDL_GL_DestroyContext(ctx);SDL_DestroyWindow(win);SDL_Quit();return ok?0:10;
 }
 SDL_ShowWindow(win);
 enum class Mode {Menu,Playing,Paused,Won,Dead};Mode mode=Mode::Menu;
 bool running=true,fireHeld=false,missionVisible=false;double cooldown=0;
 // Diagnostics are opt-in: no per-frame disk I/O in the normal game loop.
 const bool perfEnabled=std::getenv("RETRO_FPS_PERF_LOG") && std::string(std::getenv("RETRO_FPS_PERF_LOG"))=="1";
 std::ofstream perfLog;
 if(perfEnabled){perfLog.open("retro_fps_performance.csv",std::ios::trunc);perfLog<<"elapsed_s,frames,avg_frame_ms,max_frame_ms,slow_frames_50ms,avg_update_ms,avg_render_ms,avg_draw_submit_ms,avg_swap_wait_ms,spikes_33ms\n";}
 double perfElapsed=0,perfFrameTotal=0,perfFrameMax=0;unsigned perfFrames=0,perfSlow=0;
 double perfUpdateTotal=0,perfRenderTotal=0,perfDrawTotal=0,perfSwapTotal=0;unsigned perfSpikes33=0;
 std::ofstream spikeLog;
 if(perfEnabled){spikeLog.open("retro_fps_spikes.csv",std::ios::trunc);spikeLog<<"game_elapsed_s,raw_frame_ms,update_ms,draw_submit_ms,swap_wait_ms\n";}
 double perfGameElapsed=0;double lastUpdateMs=0,lastDrawMs=0,lastSwapMs=0;
 const double perfTickMs=1000.0/double(SDL_GetPerformanceFrequency());
 Uint64 titleLast=0;
 auto capture=[&](bool on){
  SDL_SetWindowMouseGrab(win,on);
  if(!SDL_SetWindowRelativeMouseMode(win,on)){
   SDL_SetWindowMouseGrab(win,false);
   std::fprintf(stderr,"Mouse capture failed: %s\n",SDL_GetError());return false;
  }
  if(on) SDL_WarpMouseInWindow(win,640,360);
  return true;
 };
 auto start=[&](){if(capture(true)){mode=Mode::Playing;fireHeld=false;}};
 Uint64 last=SDL_GetPerformanceCounter();
 while(running){
  audio.updateMusic();
  SDL_Event ev;bool pressed=false;
  while(SDL_PollEvent(&ev)){
   if(ev.type==SDL_EVENT_QUIT)running=false;
   else if(ev.type==SDL_EVENT_AUDIO_DEVICE_REMOVED){audio.shutdown();std::fprintf(stderr,"Audio endpoint removed; playback disabled until next launch\n");}
   else if(ev.type==SDL_EVENT_WINDOW_FOCUS_GAINED){if(mode==Mode::Playing && !SDL_GetWindowRelativeMouseMode(win))capture(true);}
   else if(ev.type==SDL_EVENT_WINDOW_FOCUS_LOST){capture(false);SDL_ResetKeyboard();if(mode==Mode::Playing)mode=Mode::Paused;fireHeld=false;}
   else if(ev.type==SDL_EVENT_KEY_DOWN&&!ev.key.repeat){
    if(ev.key.scancode==SDL_SCANCODE_1)combat.selectWeapon(1);
    if(ev.key.scancode==SDL_SCANCODE_2)combat.selectWeapon(2);
    if(ev.key.scancode==SDL_SCANCODE_3)combat.selectWeapon(3);
    if(ev.key.scancode==SDL_SCANCODE_F8){
     setArchitectureDiagnosticMode(architectureDiagnosticMode()==1?0:1);
     std::fprintf(stderr,"ARCHITECTURE_DIAGNOSTIC mode=%d (1=wireframe, 2=base walls hidden)\\n",architectureDiagnosticMode());
    }
    if(ev.key.scancode==SDL_SCANCODE_F9){
     setArchitectureDiagnosticMode(architectureDiagnosticMode()==2?0:2);
     std::fprintf(stderr,"ARCHITECTURE_DIAGNOSTIC mode=%d (1=wireframe, 2=base walls hidden)\\n",architectureDiagnosticMode());
    }
    if(ev.key.scancode==SDL_SCANCODE_TAB)missionVisible=!missionVisible;
    if(ev.key.scancode==SDL_SCANCODE_E && mode==Mode::Playing)player.toggleDeck(world);
    if(ev.key.scancode==SDL_SCANCODE_ESCAPE){
     if(mode==Mode::Playing){capture(false);mode=Mode::Paused;fireHeld=false;}
     else if(mode==Mode::Paused)start();else running=false;
    }
    if(ev.key.scancode==SDL_SCANCODE_RETURN){if(mode==Mode::Menu||mode==Mode::Paused)start();else if(mode==Mode::Won||mode==Mode::Dead)running=false;}
   }else if(ev.type==SDL_EVENT_MOUSE_BUTTON_DOWN){
    if(mode!=Mode::Playing){if(mode!=Mode::Won)start();}
    else if(ev.button.button==SDL_BUTTON_LEFT){fireHeld=true;pressed=true;}
   }else if(ev.type==SDL_EVENT_MOUSE_BUTTON_UP&&ev.button.button==SDL_BUTTON_LEFT)fireHeld=false;
   else if(ev.type==SDL_EVENT_MOUSE_MOTION&&mode==Mode::Playing&&SDL_GetWindowRelativeMouseMode(win))player.look(ev.motion.xrel,ev.motion.yrel);
  }
  Uint64 now=SDL_GetPerformanceCounter();double rawDt=double(now-last)/double(SDL_GetPerformanceFrequency());double dt=std::clamp(rawDt,0.,.05);last=now;
  const Uint64 updateBegin=SDL_GetPerformanceCounter();
  if(perfEnabled && mode==Mode::Playing){
   perfElapsed+=rawDt;perfGameElapsed+=rawDt;perfFrameTotal+=rawDt;perfFrameMax=std::max(perfFrameMax,rawDt);
   if(rawDt>=.033){++perfSpikes33;if(spikeLog.is_open())spikeLog<<perfGameElapsed<<','<<1000.*rawDt<<','<<lastUpdateMs<<','<<lastDrawMs<<','<<lastSwapMs<<'\n';}
   ++perfFrames;if(rawDt>=.05)++perfSlow;
   if(perfElapsed>=5.){
    perfLog<<perfElapsed<<','<<perfFrames<<','<<(1000.*perfFrameTotal/perfFrames)<<','<<(1000.*perfFrameMax)<<','<<perfSlow<<','<<(perfUpdateTotal/std::max(1u,perfFrames))<<','<<(perfRenderTotal/std::max(1u,perfFrames))<<','<<(perfDrawTotal/std::max(1u,perfFrames))<<','<<(perfSwapTotal/std::max(1u,perfFrames))<<','<<perfSpikes33<<'\n';
    perfLog.flush();perfElapsed=0;perfFrameTotal=0;perfFrameMax=0;perfFrames=0;perfSlow=0;perfUpdateTotal=0;perfRenderTotal=0;perfDrawTotal=0;perfSwapTotal=0;perfSpikes33=0;
   }
  }
  if(mode==Mode::Playing){
   const bool* k=SDL_GetKeyboardState(nullptr);
   double f=double(k[SDL_SCANCODE_W])-double(k[SDL_SCANCODE_S]);
   double s=double(k[SDL_SCANCODE_D])-double(k[SDL_SCANCODE_A]);
   player.move(world,f,s,dt);
   combat.update(world,player,dt);
   if(combat.pickupsCollected>lastPickups)audio.play("pickup");
   if(combat.attacksLanded>lastAttacks)audio.play("enemy");
   if(combat.kills>lastKills)audio.play("impact");
   lastPickups=combat.pickupsCollected;lastAttacks=combat.attacksLanded;lastKills=combat.kills;
   player.look((double(k[SDL_SCANCODE_RIGHT])-double(k[SDL_SCANCODE_LEFT]))*dt*450,
               (double(k[SDL_SCANCODE_DOWN])-double(k[SDL_SCANCODE_UP]))*dt*450);
   cooldown=std::max(0.,cooldown-dt);
   if((pressed||fireHeld||k[SDL_SCANCODE_SPACE]||k[SDL_SCANCODE_LCTRL])&&cooldown<=0){{bool fired=combat.weapon==1||(combat.weapon==2?combat.ammo>0:combat.precisionAmmo>0);bool hit=combat.fire(world,player);if(fired)audio.play("fire");if(hit)audio.play("impact");}cooldown=combat.weapon==3?.65:(combat.weapon==1?(profile.weaponStyle=="arc"?.20:profile.weaponStyle=="precision"?.48:.32):(profile.weaponStyle=="kinetic"?.20:.13));}
   if(combat.playerDead()){capture(false);mode=Mode::Dead;}
   else if(combat.objectiveComplete()){capture(false);mode=Mode::Won;}
  }
  if(now-titleLast>=SDL_GetPerformanceFrequency()/4){
  std::string title;
  if(mode==Mode::Menu)title="RETRO FPS v0.9.2 | ENTER or click to START | ESC quit";
  else if(mode==Mode::Paused)title="RETRO FPS v0.9.2 | PAUSED | ENTER or click resume | ESC resume";
  else if(mode==Mode::Dead)title="RETRO FPS v0.9.2 | GAME OVER | ENTER quit";
  else if(mode==Mode::Won)title="RETRO FPS v0.9.2 | OBJECTIVE COMPLETE - YOU WIN! | ENTER quit";
  else title="RETRO FPS v0.9.2 | WASD move | MOUSE look | click/space shoot | ESC pause | "+profile.faction+" / "+profile.objective+" / "+profile.weaponStyle+" | Time: "+std::to_string((int)combat.elapsed)+"s | Kills: "+std::to_string(combat.kills)+"/"+std::to_string(combat.enemies.size())+" | Intel: "+std::to_string(combat.intelCollected)+"/3"+" | Health: "+std::to_string(combat.playerHealth)+" | Weapon: "+(combat.weapon==1?"Blaster":combat.weapon==2?"Repeater":"Precision")+" | Ammo: "+std::to_string(combat.weapon==3?combat.precisionAmmo:combat.ammo)+" | TAB mission";
  // Changing the OS window title on every frame is unnecessary overhead.
  SDL_SetWindowTitle(win,title.c_str());titleLast=now;
  }
  const Uint64 renderBegin=SDL_GetPerformanceCounter();
  if(perfEnabled && mode==Mode::Playing){lastUpdateMs=double(renderBegin-updateBegin)*perfTickMs;perfUpdateTotal+=lastUpdateMs;}
  int width=0,height=0;SDL_GetWindowSizeInPixels(win,&width,&height);
  if(width>0&&height>0){
   renderScene(world,player,combat,width,height,mode!=Mode::Playing,missionVisible);
   const Uint64 drawEnd=SDL_GetPerformanceCounter();
   SDL_GL_SwapWindow(win);
   const Uint64 swapEnd=SDL_GetPerformanceCounter();
   if(perfEnabled && mode==Mode::Playing){lastDrawMs=double(drawEnd-renderBegin)*perfTickMs;lastSwapMs=double(swapEnd-drawEnd)*perfTickMs;perfDrawTotal+=lastDrawMs;perfSwapTotal+=lastSwapMs;perfRenderTotal+=lastDrawMs+lastSwapMs;}
  }else{SDL_Delay(50);if(perfEnabled){lastDrawMs=0;lastSwapMs=0;}}
 }
 if(perfEnabled && perfFrames){perfLog<<perfElapsed<<','<<perfFrames<<','<<(1000.*perfFrameTotal/perfFrames)<<','<<(1000.*perfFrameMax)<<','<<perfSlow<<','<<(perfUpdateTotal/std::max(1u,perfFrames))<<','<<(perfRenderTotal/std::max(1u,perfFrames))<<','<<(perfDrawTotal/std::max(1u,perfFrames))<<','<<(perfSwapTotal/std::max(1u,perfFrames))<<','<<perfSpikes33<<'\n';perfLog.flush();}
 capture(false);audio.shutdown();SDL_GL_DestroyContext(ctx);SDL_DestroyWindow(win);SDL_Quit();return 0;
}
