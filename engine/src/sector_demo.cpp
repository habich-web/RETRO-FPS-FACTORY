#include <limits>
#include <cstddef>
#include "architectural_connections.hpp"
#include "release_identity.h"
#include <random>
#include <chrono>
#include "sector_world.hpp"
#include "cathedral_geometry.hpp"
#include "cathedral_lighting.hpp"
#include "cathedral_materials.hpp"
#include "cathedral_atmosphere.hpp"
#include "sector_game.hpp"
#include "game_factory.hpp"
#include "sector_controls.hpp"
#include "procedural_sprite.hpp"
#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>
#include "cathedral_glass.hpp"
#include <vector>
#include <cstdint>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <string>
#include <cstring>
#include <array>
#include <bit>
#include <set>
#include <unordered_map>
#include <map>
#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <random>
namespace {
// Verbose geometry audits are opt-in, never part of ordinary gameplay.
bool verbosePortalAudit(){
 static const bool enabled=[](){const char* v=std::getenv("RETRO_FPS_PORTAL_AUDIT");return v&&std::strcmp(v,"1")==0;}();
 return enabled;
}
// CPU submission counters: a submission is one immediate-mode begin/end batch.
// Architectural primitives are complete submitted quads/triangles in room scopes,
// including floors, ceilings, walls and decoration, before GPU clipping/culling.
struct FrameRenderCounters {
 std::uint64_t submissions=0,architecturalPrimitives=0;
 GLenum mode=0;
 unsigned pendingVertices=0;
 bool architecturalBatch=false;
};
FrameRenderCounters frameRenderCounters;
// Assembly meshes and sliding doors are emitted outside the room audit scopes.
bool extraArchitecturalGeometry=false;
struct ArchitecturalCounterScope {
 bool previous=extraArchitecturalGeometry;
 ArchitecturalCounterScope(){extraArchitecturalGeometry=true;}
 ~ArchitecturalCounterScope(){extraArchitecturalGeometry=previous;}
};
bool submittingArchitecture();
void countedBegin(GLenum mode){
 ++frameRenderCounters.submissions;
 frameRenderCounters.mode=mode;
 frameRenderCounters.pendingVertices=0;
 frameRenderCounters.architecturalBatch=submittingArchitecture();
 glBegin(mode);
}
void countedEnd(){glEnd();frameRenderCounters.architecturalBatch=false;}
void countedVertex3d(GLdouble x,GLdouble y,GLdouble z){
 auto& c=frameRenderCounters;
 if(c.architecturalBatch){
  const unsigned stride=c.mode==GL_QUADS?4:c.mode==GL_TRIANGLES?3:0;
  if(stride && ++c.pendingVertices==stride){++c.architecturalPrimitives;c.pendingVertices=0;}
 }
 glVertex3d(x,y,z);
}
// v2.59.175: geometry probes belong to THIS executable (sector_demo),
// not the separate retro_fps renderer. Never enabled during normal play.
int activeGeometryProbe(){
 static const int mode=[](){const char* value=std::getenv("RETRO_FPS_GEOMETRY_PROBE");
 if(!value)return 0;
 return std::string(value)=="walls"?1:std::string(value)=="ceilings"?2:0;}();
 return mode;
}
// v2.59.302: depth-tested surface-owner stencil probe in the ACTUAL
// sector_demo renderer. Zero means no tagged geometry; labels are diagnostic.
int surfaceOwnerProbe(){static const int enabled=[](){const char* v=std::getenv("RETRO_FPS_SURFACE_OWNER_PROBE");return v && std::string(v)=="1" ? 1 : 0;}();return enabled;}
int stencilOwnerForPass(const char* name){
 if(std::strcmp(name,"floor")==0)return 1;
 if(std::strcmp(name,"ceiling")==0)return 2;
 if(std::strcmp(name,"wall_or_portal")==0)return 3;
 if(std::strcmp(name,"architectural_decoration")==0)return 4;
 if(std::strcmp(name,"vault_roof_geometry")==0)return 5;
 if(std::strcmp(name,"actor_sprite")==0)return 7;
 if(std::strcmp(name,"door_leaf")==0)return 8;
 return 6;
}
void setStencilOwner(const char* pass){if(surfaceOwnerProbe())glStencilFunc(GL_ALWAYS,stencilOwnerForPass(pass),0xFF);}
static bool probeWallColor=false;
static bool probeRoofColor=false;
// Probe mode bypasses material texture modulation and fog only while drawing
// ceiling/architectural geometry, preserving depth and ordinary gameplay.
struct RoofProbeTextureState {
 GLint mode=GL_MODULATE,combineRGB=GL_MODULATE,source0RGB=GL_TEXTURE;
 GLboolean fog=GL_FALSE,alpha=GL_FALSE;
 bool active=false;
 void begin(){
  if(activeGeometryProbe()!=2)return;
  glGetTexEnviv(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,&mode);
  glGetTexEnviv(GL_TEXTURE_ENV,GL_COMBINE_RGB,&combineRGB);
  glGetTexEnviv(GL_TEXTURE_ENV,GL_SOURCE0_RGB,&source0RGB);
  fog=glIsEnabled(GL_FOG);alpha=glIsEnabled(GL_ALPHA_TEST);
  active=true;
 }
 void restore(){
  if(!active)return;
  glTexEnvi(GL_TEXTURE_ENV,GL_COMBINE_RGB,combineRGB);
  glTexEnvi(GL_TEXTURE_ENV,GL_SOURCE0_RGB,source0RGB);
  glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,mode);
  if(fog)glEnable(GL_FOG);else glDisable(GL_FOG);
  if(alpha)glEnable(GL_ALPHA_TEST);else glDisable(GL_ALPHA_TEST);
  active=false;
 }
};
static RoofProbeTextureState roofProbeTextureState;
void beginRoofProbe(){
 if(activeGeometryProbe()!=2)return;
 roofProbeTextureState.begin();
 glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_COMBINE);
 glTexEnvi(GL_TEXTURE_ENV,GL_COMBINE_RGB,GL_REPLACE);
 glTexEnvi(GL_TEXTURE_ENV,GL_SOURCE0_RGB,GL_PRIMARY_COLOR);
 glDisable(GL_FOG);glDisable(GL_ALPHA_TEST);
}
void endRoofProbe(bool fogWasEnabled,bool alphaWasEnabled){
 (void)fogWasEnabled;(void)alphaWasEnabled;
 roofProbeTextureState.restore();
}

static unsigned long long probeWallVertices=0,probeRoofColors=0;
void geometryProbeColor(float r,float g,float b){
 if(activeGeometryProbe()==1 && probeWallColor){++probeWallVertices;glColor3f(0.f,1.f,1.f);}
 else if(activeGeometryProbe()==2 && probeRoofColor){++probeRoofColors;glColor3f(1.f,0.f,0.f);}
 else glColor3f(r,g,b);
}
// Intercept color submission only in sector_demo's genuine geometry draw path.
#define glColor3f geometryProbeColor
struct Settings {double sensitivity=.0025;double speed=4.;double fov=.90;};
Settings loadSettings(){Settings c;std::ifstream file("config/sector_settings.cfg");if(!file)file.open("sector_settings.cfg");std::string line;
 while(std::getline(file,line)){auto cut=line.find('=');if(cut==std::string::npos)continue;
 auto key=line.substr(0,cut);try{double n=std::stod(line.substr(cut+1));
 if(key=="mouse_sensitivity")c.sensitivity=std::clamp(n,.0002,.02);
 if(key=="movement_speed")c.speed=std::clamp(n,1.,12.);
 if(key=="fov_degrees")c.fov=std::clamp(n,45.,110.)*3.141592653589793/180.;
}catch(...){}}
 return c;}
std::string packageDir;
struct Sound {
 SDL_AudioStream* stream=nullptr;std::array<std::vector<float>,6> clips;
 Sound(){SDL_AudioSpec spec{};spec.format=SDL_AUDIO_F32;spec.channels=1;spec.freq=22050;
 stream=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,nullptr,nullptr);
 if(stream)SDL_ResumeAudioStreamDevice(stream);
 else std::fprintf(stderr,"AUDIO: playback unavailable (%s); continuing silently. Check Windows output device, or use the no-audio launcher.\n",SDL_GetError());
 for(int kind=0;kind<6;++kind){int count=kind==4?22050:kind==3?7000:kind==0?4300:kind==5?9000:2500;auto& out=clips[kind];out.reserve(count);
 uint32_t noise=0x8fe2a31u+kind*0x101u;
 for(int i=0;i<count;++i){double t=double(i)/22050.;double fade=std::pow(1.-double(i)/count,kind==0?2.:1.6);
 noise=noise*1664525u+1013904223u;double n=double((noise>>16)&65535)/32768.-1.;double x=0;
 if(kind==5)x=.55*n+.45*std::sin(2*3.141592653589793*(85*t-25*t*t));
 if(kind==0)x=.7*n+.3*std::sin(2*3.141592653589793*(140*t-70*t*t));
 if(kind==1)x=.6*n+.4*std::sin(2*3.141592653589793*80*t);
 if(kind==2)x=std::sin(2*3.141592653589793*(620*t+350*t*t));
 if(kind==4)x=.2*std::sin(2*3.141592653589793*57*t)+.08*n;
 if(kind==3)x=std::sin(2*3.141592653589793*(80*t-20*t*t))+.2*n;
 out.push_back(float(x*fade*.24));}}
if(!packageDir.empty()){
 std::ifstream f(std::filesystem::path(packageDir)/"assets"/"ambience.wav",std::ios::binary);
 std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(f)),{});
 auto le16=[&](size_t i){return unsigned(bytes[i])|(unsigned(bytes[i+1])<<8);};
 auto le32=[&](size_t i){return unsigned(bytes[i])|(unsigned(bytes[i+1])<<8)|(unsigned(bytes[i+2])<<16)|(unsigned(bytes[i+3])<<24);};
 if(bytes.size()>=44&&bytes.size()<=22050*2*30+44&&std::string((char*)bytes.data(),4)=="RIFF"&&std::string((char*)bytes.data()+8,4)=="WAVE"&&le16(20)==1&&le16(22)==1&&le32(24)==22050&&le16(34)==16&&std::string((char*)bytes.data()+36,4)=="data"){
  unsigned n=le32(40);if(n<=bytes.size()-44&&n%2==0){clips[4].clear();clips[4].reserve(n/2);for(unsigned i=0;i<n;i+=2){int16_t v=int16_t(le16(44+i));clips[4].push_back(float(v)/32768.f);}}
 }
 } }
 void play(int kind){if(stream&&kind>=0&&kind<6){auto& a=clips[kind];SDL_PutAudioStreamData(stream,a.data(),int(a.size()*sizeof(float)));}}
 void close(){if(stream){SDL_DestroyAudioStream(stream);stream=nullptr;}}
 ~Sound(){close();}
};
GLuint loadPPM(const std::string& path){
 std::ifstream f(path,std::ios::binary);std::string magic;int w=0,h=0,maxv=0;
 if(!(f>>magic>>w>>h>>maxv)||magic!="P6"||w!=64||h!=64||maxv!=255)return 0;
 f.get();std::vector<unsigned char> rgb(size_t(w)*h*3);f.read((char*)rgb.data(),std::streamsize(rgb.size()));if(f.gcount()!=std::streamsize(rgb.size()))return 0;
 std::vector<unsigned char> rgba(size_t(w)*h*4);for(size_t i=0;i<size_t(w)*h;++i){for(int c=0;c<3;++c)rgba[i*4+c]=rgb[i*3+c];rgba[i*4+3]=255;}
 GLuint id=0;glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());return id;
}
std::array<int,3> factoryPalette{{120,90,70}};
uint32_t artSeed=1;
struct Art {GLuint cathedralFloor=0,cathedralFloorAlt=0,basalt=0,metal=0,wall=0,floor=0,ceiling=0,enemy=0,health=0,ammo=0,weapon=0,heavy=0,runner=0,weapon2=0,wallAlt=0,floorAlt=0,ceilingAlt=0,barrel=0,key=0,switchPanel=0,cache=0,prop=0,enemyBack=0,enemySide=0,enemyWalk=0,enemyAttack=0,ornament=0,spire=0,crystal=0,arch=0;};
// Architectural material atlas generated from the game seed; opaque world materials
// remain opaque, unlike alpha-cutout sprites. Pattern changes at brick, panel and
// micro-detail scales without relying on external images.
std::vector<unsigned char> architecturalMaterial(int style,int w,int h){
 std::vector<unsigned char> data(size_t(w)*h*4,255);
 const uint32_t theme=procedural_art::mix(artSeed^uint32_t(style)*0x9e3779b9u);
 const int family=int((theme>>7)%4);
 for(int y=0;y<h;++y)for(int x=0;x<w;++x){
  int cellW=style==0||style==10?24:style==1||style==11?16:32;
  int cellH=style==0||style==10?12:style==1||style==11?16:24;
  int stagger=(y/cellH)%2*(cellW/2);
  int xx=(x+stagger)%cellW,yy=y%cellH;
  bool seam=(xx<2||yy<2);
  bool bevel=(xx==2||yy==2||xx==cellW-1||yy==cellH-1);
  uint32_t tile=procedural_art::mix(theme^uint32_t((x+stagger)/cellW)*0x85ebca6bu^uint32_t(y/cellH)*0xc2b2ae35u);
  uint32_t grain=procedural_art::mix(theme^uint32_t(x)*0x27d4eb2du^uint32_t(y)*0x165667b1u);
  int variation=int(tile%27)-13, noise=int(grain%13)-6;
  int shade=variation+noise+(bevel?19:0)-(seam?53:0);
  bool inset=(xx>cellW/4&&xx<cellW*3/4&&yy>cellH/4&&yy<cellH*3/4);
  if(family==1&&inset)shade-=15;
  if(family==2&&((xx+yy)%19<2))shade+=19;
  if(family==3&&xx>4&&xx<7)shade+=24;
  const int base[3]={factoryPalette[0],factoryPalette[1],factoryPalette[2]};
  int r=base[0]+shade+(style==2||style==12?-24:0);
  int g=base[1]+shade+(style==1||style==11?6:0);
  int bl=base[2]+shade+(style==2||style==12?22:0);
  if((style==10||style==12)&&yy==cellH/2&&xx>3&&xx<cellW-3){r+=34;g+=37;bl+=45;}
  size_t i=(size_t(y)*w+x)*4;
  data[i]=uint8_t(std::clamp(r,12,245));data[i+1]=uint8_t(std::clamp(g,12,245));data[i+2]=uint8_t(std::clamp(bl,12,245));
 }
 return data;
}
// Seeded cathedral-specific masonry and riveted metal material atlases.
std::vector<unsigned char> cathedralSurface(bool metal){
 const int w=128,h=128;std::vector<unsigned char> out(size_t(w)*h*4,255);
 for(int y=0;y<h;++y)for(int x=0;x<w;++x){
  int bw=32,bh=metal?32:16,offset=metal?0:((y/bh)&1)*16;
  int tx=(x+offset)%bw,ty=y%bh;
  uint32_t grain=procedural_art::mix(artSeed^uint32_t(x*73856093u)^uint32_t(y*19349663u));
  // v2.14: multi-scale deterministic mineral grain and dressed stone faces.
  const uint32_t coarse=procedural_art::mix(artSeed^uint32_t((x/8)*911382323u)^uint32_t((y/8)*972663749u));
  // Wrap the staggered block identity as well as its texels: the stone
  // crossing the atlas edge must keep one mineral tint on both halves.
  const uint32_t slab=procedural_art::mix(artSeed^uint32_t(((x+offset)/bw)%(w/bw))*2654435761u^uint32_t(y/bh)*2246822519u);
  int noise=int(grain%19)-9+int(coarse%19)-9+int(slab%27)-13;
  bool seam=tx<2||ty<2,bevel=tx==2||ty==2||tx==30||ty==bh-2;
  bool rivet=metal&&(tx==6||tx==25)&&(ty==6||ty==25);
  bool inlay=metal&&tx>12&&tx<20&&ty>5&&ty<bh-5;
  // v2.59.220: high-contrast hand-dressed blocks and engraved brass panels.
  const bool chisel=!metal && ((tx==5 || tx==26) && ty>4 && ty<bh-3);
  const bool panelBorder=metal&&(tx==3||tx==28||ty==3||ty==28);
  const bool engraved=metal&&((tx+ty==31)||(tx==ty))&&tx>7&&tx<25;
  // v2.152: improve the actual cathedral solid-wall material, not another
  // overlay. Staggered courses, inset tooling, mineral veins and edge wear
  // are all generated inside the existing basalt atlas (no new draw calls).
  // Metal retains its original atlas, protecting industrial themes.
  const bool stoneFace=!metal && tx>3 && tx<29 && ty>3 && ty<bh-3;
  const uint32_t tooling=procedural_art::mix(slab ^ uint32_t(tx*83492791u) ^ uint32_t(ty*2654435761u));
  const bool hairline=stoneFace && ((tx+int(slab%13u)+ty*3)%23==0) && ty>5;
  const bool dressedEdge=stoneFace && (tx==4 || tx==28 || ty==4 || ty==bh-4);
  const bool mineralVein=stoneFace && ((tx*7+ty*11+int(coarse%29u))%37==0);
  const bool chiselMark=stoneFace && ((tx+int(tooling%5u))%9==0) && (ty%4==1);
  int shade=noise-(seam?65:0)+(bevel?37:0)+(rivet?95:0)+(inlay?22:0)
    -(chisel?15:0)+(panelBorder?44:0)+(engraved?28:0);
  if(!metal){
   shade+=(dressedEdge?12:0)-(hairline?29:0)-(mineralVein?13:0)+(chiselMark?9:0);
   if(stoneFace)shade+=int((slab>>9)%17u)-8;
  }
  if(!metal && tx>3 && tx<bw-3 && ty>3 && ty<bh-3 && (grain&127u)==0u)shade-=32;
  size_t i=(size_t(y)*w+x)*4;
  // v2.154: increase *actual wall atlas* relief without adding coplanar
  // geometry. Dark mortar, brighter dressed bevels, and a restrained cool
  // blue-grey stone face give masonry depth even under neutral illumination.
  // Metal retains its exact previous palette for non-cathedral environments.
  const int stoneRelief=!metal ? (seam?-12:(bevel?11:(stoneFace?3:0))) : 0;
  // Material variation lives in the opaque atlas, preserving every sealed
  // wall, vault and portal envelope. Broad slab tints survive at gameplay
  // distance; small tool marks remain a close-range detail.
  const int mineral=!metal?int((slab>>17)%5u)-2:0;
  const int stoneR=metal?113:110+mineral*4;
  const int stoneG=metal?83:105+mineral;
  const int stoneB=metal?46:109-mineral*3;
  if(!metal){
   // Broad, block-local dressing survives at gameplay distance. Keep the
   // mortar bed continuous; all relief stays in this fully opaque atlas.
   // Local coordinates also keep a wrapped staggered block one material.
   const int dressing=int((slab>>24)%3u);
   const int bedDistance=std::min(ty-2,bh-2-ty);
   const int headDistance=std::min(tx-2,bw-2-tx);
   if(!seam){
    const int bedShadow=std::max(0,3-bedDistance);
    const int headShadow=std::max(0,3-headDistance);
    shade-=bedShadow*3+headShadow*2;
   }
   if(stoneFace){
    // Quiet the per-texel speckle so warmer limestone, cool basalt and
    // dressed faces read as stones rather than equally noisy rectangles.
    shade-=int(grain%19)-9;
    shade+=(int(grain%19)-9)/3;
    const int crown=std::min({tx-3,29-tx,ty-3,bh-3-ty});
    shade+=std::min(crown,3)*(dressing==0?3:1);
    const int rake=(tx+int((slab>>12)%7u))%7;
    if(dressing==1 && rake==0)shade-=5;
    if(dressing==2 && ty==6 && tx>7 && tx<25)shade+=4;
   }
   // Consistent top/left light and bottom/right occlusion give the dressed
   // edges depth without displacing vertices into a walking aperture.
   const int edgeLight=(ty==2?16:0)+(tx==2?8:0)
                      -(ty==bh-2?19:0)-(tx==bw-2?12:0);
   const bool jointLip=(ty==bh-3 || tx==bw-3) && !seam;
   const int pore=stoneFace && (tooling&63u)==0u?12:0;
   shade+=edgeLight-(jointLip?7:0)-pore;
  }
  out[i]=uint8_t(std::clamp(stoneR+shade+stoneRelief,5,245));
  out[i+1]=uint8_t(std::clamp(stoneG+shade+stoneRelief,5,245));
  out[i+2]=uint8_t(std::clamp(stoneB+shade+stoneRelief,5,245));
 }
 return out;
}
// v2.59.220: floor is a full material system rather than flat repeating brick.
// Seeded basalt flagstones with brass intersections, beveled edges, microcracks
// and mineral flecks. This modifies visible floor texture, not floor collision.
std::vector<unsigned char> cathedralFloorSurface(bool alternate){
 const int w=128,h=128;std::vector<unsigned char> out(size_t(w)*h*4,255);
 const uint32_t salt=procedural_art::mix(artSeed^(alternate?0x5a17b3c1u:0x8f2d716bu));
 for(int y=0;y<h;++y)for(int x=0;x<w;++x){
  const int tile=32,tx=x%tile,ty=y%tile;
  const uint32_t slab=procedural_art::mix(salt^uint32_t(x/tile)*0x9e3779b9u^uint32_t(y/tile)*0x85ebca6bu);
  const uint32_t fleck=procedural_art::mix(salt^uint32_t(x)*0xc2b2ae35u^uint32_t(y)*0x27d4eb2du);
  const bool grout=tx<4||ty<4;
  const bool bevel=tx==4||ty==4||tx==29||ty==29;
  const bool brass=(tx<3&&ty<3)||(tx==16&&ty==16);
  const bool crack=(((x*3+y*7+int(slab%23))%47==0)||((x*7-y*3+int(slab%31))%59==0))&&tx>6&&tx<27&&ty>6&&ty<27;
  const int noise=int(fleck%27)-13+int(slab%35)-17;
  const int shade=noise-(grout?85:0)+(bevel?48:0)-(crack?44:0);
  const size_t i=(size_t(y)*w+x)*4;
  const int base=alternate?96:112;
  out[i]=uint8_t(std::clamp((brass?190:base+14)+shade,5,245));
  out[i+1]=uint8_t(std::clamp((brass?139:base+4)+shade,5,245));
  out[i+2]=uint8_t(std::clamp((brass?57:base-6)+shade,5,245));
 }
 return out;
}
GLuint cathedralFloorTexture(bool alternate){
 const auto pixels=cathedralFloorSurface(alternate);GLuint id=0;glGenTextures(1,&id);
 glBindTexture(GL_TEXTURE_2D,id);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,128,128,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());return id;
}
GLuint cathedralTexture(bool metal){
 auto pixels=cathedralSurface(metal);GLuint id=0;glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,128,128,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());return id;
}
GLuint texture(int style,int w=64,int h=64){
 std::vector<unsigned char> data=(style==0||style==1||style==2||style==10||style==11||style==12)?
  architecturalMaterial(style,w,h):procedural_art::sprite(style,artSeed,factoryPalette,w,h);
 GLuint id=0;glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,style==0||style==1||style==2||style==10||style==11||style==12?GL_REPEAT:GL_CLAMP_TO_EDGE);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,style==0||style==1||style==2||style==10||style==11||style==12?GL_REPEAT:GL_CLAMP_TO_EDGE);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,data.data());return id;
}
Art createArt(){
 // Assign by semantic slot: adding cathedral handles must not shift the
 // factory atlases into actor sprites or leave decorative handles at zero.
 Art a{};
 a.basalt=cathedralTexture(false);a.metal=cathedralTexture(true);
 a.wall=texture(0);
 a.floor=texture(1);
 a.ceiling=texture(2);
 a.enemy=texture(3);
 a.health=texture(4);
 a.ammo=texture(5);
 a.weapon=texture(6);
 a.heavy=texture(7);
 a.runner=texture(8);
 a.weapon2=texture(9);
 a.wallAlt=texture(10);
 a.floorAlt=texture(11);
 a.ceilingAlt=texture(12);
 a.barrel=texture(13);
 a.key=texture(14);
 a.switchPanel=texture(15);
 a.cache=texture(16);
 a.prop=texture(17);
 a.enemyBack=texture(18);
 a.enemySide=texture(19);
 a.enemyWalk=texture(20);
 a.enemyAttack=texture(21);
 a.ornament=texture(22);
 a.spire=texture(23);
 a.crystal=texture(24);
 a.arch=texture(25);
 // v2.70: Keep the generic floor slots intact for generated packages.
 // Gothic rooms have their own independently owned atlas handles. Previously
 // four cathedral floor textures were allocated (two in generic slots and two
 // in Gothic slots), and package replacement discarded half of that work.
 // This also ensures a non-Gothic room cannot silently inherit Gothic stone.
 a.cathedralFloor=cathedralFloorTexture(false);
 a.cathedralFloorAlt=cathedralFloorTexture(true);
 if(!packageDir.empty()){
  GLuint* targets[]={&a.wall,&a.floor,&a.ceiling};for(int i=0;i<3;++i){auto file=std::filesystem::path(packageDir)/"assets"/("texture"+std::to_string(i)+".ppm");GLuint id=loadPPM(file.string());if(id){glDeleteTextures(1,targets[i]);*targets[i]=id;}}
 }return a;}
void billboard(sector::V pos,double bottom,double tall,double wide,double yaw,GLuint tex,double frame=0){
 sector::V side{-std::sin(yaw)*wide*.5,std::cos(yaw)*wide*.5};glBindTexture(GL_TEXTURE_2D,tex);
 countedBegin(GL_QUADS);glTexCoord2d(0,1);countedVertex3d(pos.x-side.x,bottom,-pos.y+side.y);
 glTexCoord2d(1,1);countedVertex3d(pos.x+side.x,bottom,-pos.y-side.y);
 glTexCoord2d(1,0);countedVertex3d(pos.x+side.x,bottom+tall,-pos.y-side.y);
 glTexCoord2d(0,0);countedVertex3d(pos.x-side.x,bottom+tall,-pos.y+side.y);countedEnd();}
// v2.59.97: opt-in provenance trace of vertices ACTUALLY submitted by the
// cathedral architecture pass. No tracing overhead except a branch by default.
// RETRO_FPS_ARCH_TRACE=1 writes reports/sector_architecture_vertices.csv on exit.
// Coordinates are world-space x/y/z; owner room identifies the emitting pass.
struct ArchitectureTrace {
 int owner=-1;
 bool enabled=false;
 size_t count=0;
 std::ofstream out;
 ArchitectureTrace(){const char* e=std::getenv("RETRO_FPS_ARCH_TRACE");enabled=e&&std::string(e)=="1";
  if(enabled){std::filesystem::create_directories("reports");
   out.open("reports/sector_architecture_vertices.csv",std::ios::trunc);
   if(out)out<<"room,x,y,z\n";else enabled=false;}}
 void vertex(sector::V p,double z){if(enabled&&owner>=0&&count<1500000){out<<owner<<','<<p.x<<','<<p.y<<','<<z<<'\n';++count;}}
};
ArchitectureTrace& architectureTrace(){static ArchitectureTrace t;return t;}
bool submittingArchitecture(){return extraArchitecturalGeometry || architectureTrace().owner>=0;}
struct ArchitectureTraceScope {int previous;explicit ArchitectureTraceScope(int room){auto& t=architectureTrace();previous=t.owner;t.owner=room;}
 ~ArchitectureTraceScope(){architectureTrace().owner=previous;}};
// v2.59.97: keep provenance for the entire room renderer, not just ornamentation.
// Nested scopes restore their caller, including the existing architecture scope.
struct PrimitivePassScope {
 const char* previous;
 explicit PrimitivePassScope(const char* name);
 ~PrimitivePassScope();
};
const char*& currentPrimitivePass(){static const char* pass="unscoped";return pass;}
PrimitivePassScope::PrimitivePassScope(const char* name):previous(currentPrimitivePass()){currentPrimitivePass()=name;setStencilOwner(name);}
PrimitivePassScope::~PrimitivePassScope(){currentPrimitivePass()=previous;setStencilOwner(previous);}
// v2.59.97: capture the actual immediate-mode architectural primitives, not
// only wallQuad surfaces. This includes decorative untextured GL_QUADS and
// roof triangles emitted through v(). No GL readback or visual verdict implied.
struct PrimitiveAudit {
 bool enabled=false; GLenum mode=0; int room=-1; const char* pass="unscoped"; size_t rows=0;
 std::vector<std::array<double,3>> vertices; std::ofstream out;
 PrimitiveAudit(){const char* e=std::getenv("RETRO_FPS_PRIMITIVE_AUDIT");enabled=e&&std::string(e)=="1";
  if(enabled){std::filesystem::create_directories("reports");out.open("reports/sector_architecture_primitives.csv",std::ios::trunc);
   if(out)out<<"room,primitive,vertex_count,min_x,max_x,min_y,max_y,min_z,max_z,vertices,render_pass\n";
   else enabled=false;}}
 void begin(GLenum m){mode=m;vertices.clear();room=architectureTrace().owner;pass=currentPrimitivePass();}
 void vertex(sector::V p,double z){if(enabled&&mode&&(mode==GL_QUADS||mode==GL_TRIANGLES)&&vertices.size()<250000)
   vertices.push_back({p.x,p.y,z});}
 void end(){if(!enabled||rows>=250000||vertices.empty()){vertices.clear();mode=0;return;}
  const size_t stride=mode==GL_QUADS?4:3;
  for(size_t i=0;i+stride<=vertices.size()&&rows<250000;i+=stride){
   double minx=vertices[i][0],maxx=minx,miny=vertices[i][1],maxy=miny,minz=vertices[i][2],maxz=minz;
   for(size_t j=i;j<i+stride;++j){const auto& v=vertices[j];minx=std::min(minx,v[0]);maxx=std::max(maxx,v[0]);
    miny=std::min(miny,v[1]);maxy=std::max(maxy,v[1]);minz=std::min(minz,v[2]);maxz=std::max(maxz,v[2]);}
   out<<room<<','<<(stride==4?"quad":"triangle")<<','<<stride<<','<<minx<<','<<maxx<<','<<miny<<','<<maxy<<','<<minz<<','<<maxz<<",\"";
   for(size_t j=i;j<i+stride;++j){if(j>i)out<<';';out<<vertices[j][0]<<':'<<vertices[j][1]<<':'<<vertices[j][2];}
   out<<char(34)<<','<<pass<<'\n';++rows;
  }vertices.clear();mode=0;
 }
};
PrimitiveAudit& primitiveAudit(){static PrimitiveAudit audit;return audit;}
void auditedBegin(GLenum mode){if(primitiveAudit().enabled)primitiveAudit().begin(mode);countedBegin(mode);}
void auditedEnd(){if(primitiveAudit().enabled)primitiveAudit().end();countedEnd();}
// Stream consecutive independent primitives without sorting or buffering them.
// Scope this inside the wall owner so audit attribution and stencil state never
// cross a wall boundary. All texture/matrix/depth changes stay outside the scope.
static bool referenceDraw=false; // Only enabled for untimed regression renders.
class OrderedArchitectureBatch {
 GLenum mode_=0;
public:
 OrderedArchitectureBatch()=default;
 OrderedArchitectureBatch(const OrderedArchitectureBatch&)=delete;
 OrderedArchitectureBatch& operator=(const OrderedArchitectureBatch&)=delete;
 ~OrderedArchitectureBatch(){if(mode_)auditedEnd();}
 void begin(GLenum mode){
  if(mode_==mode)return;
  if(mode_)auditedEnd();
  auditedBegin(mode);mode_=mode;
 }
};

void v(sector::V p,double z){auto& t=architectureTrace();if(t.enabled&&t.owner>=0)t.vertex(p,z);
 if(primitiveAudit().enabled)primitiveAudit().vertex(p,z);countedVertex3d(p.x,z,-p.y);}
// Ear-clipping triangulation handles concave sector outlines without fan overlap.
void litWallVertex(sector::V point,double z,float baseR,float baseG,float baseB,bool neutralStone=false,bool flatWallProbeActive=false,double wallBottom=0.0,double wallTop=10.0,double bayU=0.5);
// The cathedral canopy replaces (not overlays) the old flat ceiling.
// Keep this decision consistent with architecture() below.
bool computeRoomHasVaultCanopy(const sector::Room& r){
 if(r.walls.empty() || !std::isfinite(r.floor) || !std::isfinite(r.ceil) || r.ceil<=r.floor)return false;
 double minX=1e9,maxX=-1e9,minY=1e9,maxY=-1e9;
 for(const auto& wall:r.walls){
  // A non-finite vertex must never transfer ceiling ownership to a vault.
  // Otherwise the planar ceiling is suppressed while the vault emits no mesh.
  if(!std::isfinite(wall.a.x)||!std::isfinite(wall.a.y)||
     !std::isfinite(wall.b.x)||!std::isfinite(wall.b.y))return false;
  minX=std::min(minX,wall.a.x);maxX=std::max(maxX,wall.a.x);
  minY=std::min(minY,wall.a.y);maxY=std::max(maxY,wall.a.y);}
 // v2.25: The vault is a rectangle mesh. Never replace a nonrectangular
 // sector ceiling with that mesh: its bounding box leaves open sky slivers.
 // v2.30: a rectangle may have subdivided collinear wall segments.
 // Reject concave/L-shaped footprints by requiring full bounding-box area.
 if(r.walls.size()<4)return false;
 double twiceArea=0.;
 for(size_t i=0;i<r.walls.size();++i){
  const auto& a=r.walls[i].a;
  const auto& b=r.walls[(i+1)%r.walls.size()].a;
  twiceArea+=a.x*b.y-b.x*a.y;
 }
 const double boxArea=(maxX-minX)*(maxY-minY);
 if(boxArea<=0. || std::abs(std::abs(twiceArea)*.5-boxArea)>boxArea*1e-5)return false;
 const double tolerance=1e-4;
 for(size_t i=0;i<r.walls.size();++i){
  const auto& edge=r.walls[i];
  const auto& a=edge.a;const auto& b=edge.b;
  const auto& next=r.walls[(i+1)%r.walls.size()].a;
  if(std::abs(b.x-next.x)>tolerance || std::abs(b.y-next.y)>tolerance)return false;
  // v2.32: degenerate wall segments must not acquire vaulted-roof ownership.
  if(std::hypot(a.x-b.x,a.y-b.y)<tolerance)return false;
  const bool horizontal=std::abs(a.y-b.y)<tolerance &&
    (std::abs(a.y-minY)<tolerance || std::abs(a.y-maxY)<tolerance);
  const bool vertical=std::abs(a.x-b.x)<tolerance &&
    (std::abs(a.x-minX)<tolerance || std::abs(a.x-maxX)<tolerance);
  if(!(horizontal||vertical))return false;
 }
 return cathedral::hasVaultCanopy(r.outdoor,r.kind,int(r.walls.size()),
                                 maxX-minX,maxY-minY,r.ceil-r.floor);
}
// Cache only within a render invocation: room geometry cannot change during it.
struct VaultOwnershipFrame {
 std::unordered_map<const sector::Room*,bool> canopy,adaptive;
 bool active=false;
};
VaultOwnershipFrame vaultOwnershipFrame;
struct VaultOwnershipScope {
 VaultOwnershipScope(){vaultOwnershipFrame.canopy.clear();vaultOwnershipFrame.adaptive.clear();vaultOwnershipFrame.active=true;}
 ~VaultOwnershipScope(){vaultOwnershipFrame.active=false;}
};
bool roomHasVaultCanopy(const sector::Room& r){
 if(!vaultOwnershipFrame.active)return computeRoomHasVaultCanopy(r);
 auto& cache=vaultOwnershipFrame.canopy;
 auto it=cache.find(&r);if(it!=cache.end())return it->second;
 return cache.emplace(&r,computeRoomHasVaultCanopy(r)).first->second;
}
// v2.33: One ceiling owner for every indoor cathedral room.
bool computeRoomUsesAdaptiveVault(const sector::Room& r){
 if(r.outdoor || r.kind<72 || r.kind>79 || r.walls.size()<4 || roomHasVaultCanopy(r) ||
    !std::isfinite(r.floor)||!std::isfinite(r.ceil)||r.ceil<=r.floor)return false;
 double minX=1e9,maxX=-1e9,minY=1e9,maxY=-1e9;
 for(const auto& w:r.walls){
  if(!std::isfinite(w.a.x)||!std::isfinite(w.a.y)||
     !std::isfinite(w.b.x)||!std::isfinite(w.b.y))return false;
  minX=std::min(minX,w.a.x);maxX=std::max(maxX,w.a.x);
  minY=std::min(minY,w.a.y);maxY=std::max(maxY,w.a.y);}
 // v2.306: Ownership must reject not only proper crossings, but also
 // collinear overlaps and non-adjacent endpoint contacts. Both can cause
 // the adaptive roof triangulator to stall after suppressing the flat roof.
 double signedArea=0.0;
 for(size_t i=0;i<r.walls.size();++i){
  const auto& a=r.walls[i].a;
  const auto& b=r.walls[(i+1)%r.walls.size()].a;
  signedArea+=a.x*b.y-b.x*a.y;
 }
 const double footprintArea=(maxX-minX)*(maxY-minY);
 if(!std::isfinite(signedArea)||!std::isfinite(footprintArea)||
    footprintArea<=1e-8||std::abs(signedArea)<=footprintArea*1e-8)return false;
 // v2.307: roof ownership must be decided from the same closed wall chain
 // used by surface triangulation. An open chain may have a plausible shoelace
 // area when reconstructed from A vertices, but no valid vaulted perimeter.
 // Check continuity BEFORE intersection tests so malformed sectors cannot
 // suppress their planar ceiling while the adaptive roof fails to close.
 for(size_t i=0;i<r.walls.size();++i){
  const auto& wall=r.walls[i];
  const auto& next=r.walls[(i+1)%r.walls.size()];
  if(std::hypot(wall.a.x-wall.b.x,wall.a.y-wall.b.y)<1e-4 ||
     std::hypot(wall.b.x-next.a.x,wall.b.y-next.a.y)>1e-4)return false;
 }
 const auto orientation=[](sector::V a,sector::V b,sector::V c){
  return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
 };
 const auto onSegment=[&](sector::V a,sector::V b,sector::V p){
  const double eps=1e-8;
  return std::abs(orientation(a,b,p))<=eps &&
   p.x>=std::min(a.x,b.x)-eps && p.x<=std::max(a.x,b.x)+eps &&
   p.y>=std::min(a.y,b.y)-eps && p.y<=std::max(a.y,b.y)+eps;
 };
 for(size_t i=0;i<r.walls.size();++i){
  const auto a=r.walls[i].a,b=r.walls[(i+1)%r.walls.size()].a;
  for(size_t j=i+1;j<r.walls.size();++j){
   if(j==i+1||(i==0&&j+1==r.walls.size()))continue;
   const auto c=r.walls[j].a,d=r.walls[(j+1)%r.walls.size()].a;
   const double ac=orientation(a,b,c),ad=orientation(a,b,d);
   const double ca=orientation(c,d,a),cb=orientation(c,d,b);
   if((ac>1e-8&&ad< -1e-8||ac< -1e-8&&ad>1e-8)&&
      (ca>1e-8&&cb< -1e-8||ca< -1e-8&&cb>1e-8))return false;
   if(onSegment(a,b,c)||onSegment(a,b,d)||
      onSegment(c,d,a)||onSegment(c,d,b))return false;
  }
 }
 return cathedral::hasVaultCanopy(false,r.kind,int(r.walls.size()),maxX-minX,maxY-minY,r.ceil-r.floor);
}
bool roomUsesAdaptiveVault(const sector::Room& r){
 if(!vaultOwnershipFrame.active)return computeRoomUsesAdaptiveVault(r);
 auto& cache=vaultOwnershipFrame.adaptive;
 auto it=cache.find(&r);if(it!=cache.end())return it->second;
 return cache.emplace(&r,computeRoomUsesAdaptiveVault(r)).first->second;
}
sector::V roomFacingNormal(const sector::Room& room,sector::V edge);
static bool isGothicMasonryKind(int kind);
void surface(const sector::Room& r,bool ceiling,const Art& art,bool thresholdMasonry=false){
 if(r.outdoor&&ceiling)return;
 // Do not mutate OpenGL texture state for malformed/empty surfaces.
 // A zero-wall sector must not leak a new bound atlas into later passes.
 const int n=(int)r.walls.size();if(n<3)return;
 // Reject nonfinite boundaries and floor/ceiling heights before any GL calls.
 // A single NaN vertex can invalidate triangulation and leak a missing plane.
 if(!std::isfinite(r.floor)||!std::isfinite(r.ceil)||r.ceil<=r.floor)return;
 for(const auto& edge:r.walls){
  if(!std::isfinite(edge.a.x)||!std::isfinite(edge.a.y)||
     !std::isfinite(edge.b.x)||!std::isfinite(edge.b.y)||
     !std::isfinite(r.floorAt(edge.a)))return;
 }
 // A vault owns this ceiling; return before touching OpenGL state.
 if(ceiling&&(roomHasVaultCanopy(r)||roomUsesAdaptiveVault(r)))return;
 // Surface submissions share OpenGL state with wall, roof and trim passes.
 // Restore the incoming atlas, texture enable and vertex color even on
 // early triangulation exits or after untextured cathedral aisle edging.
 struct SurfaceTextureState {
  GLboolean enabled=GL_FALSE;
  GLint binding=0;
  GLfloat color[4]={1.f,1.f,1.f,1.f};
  SurfaceTextureState(){
   enabled=glIsEnabled(GL_TEXTURE_2D);
   glGetIntegerv(GL_TEXTURE_BINDING_2D,&binding);
   glGetFloatv(GL_CURRENT_COLOR,color);
  }
  ~SurfaceTextureState(){
   glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(binding));
   if(enabled)glEnable(GL_TEXTURE_2D);else glDisable(GL_TEXTURE_2D);
   glColor4fv(color);
  }
 } surfaceTextureState;
 // A planar ceiling at r.ceil is below the elevated vault for most pixels
 // when viewed from inside, and wins the depth test. Do not render both.
 // Match the existing cathedral-view wall continuity for distant surfaces
 // visible through doors, plus physically validated entrance rooms on either side.
 const bool gothicCeiling=ceiling && !r.outdoor && ((r.kind>=72 && r.kind<=79)||thresholdMasonry);
 // v2.67: a cathedral's remaining planar ceiling must use the same dressed
 // stone material as its Gothic masonry, not the randomized factory ceiling
 // atlas (whose seed-dependent palette can be intensely green).
 const float brightness=std::max(.60f,1.f-.065f*float(r.kind%5));
 // The per-vertex lighting call below owns glColor; setting it here alone
 // was overwritten for every triangle and left cathedral ceilings untinted.
 glEnable(GL_TEXTURE_2D);
 // v2.70: cathedral floor and ceiling must both avoid the generic factory
 // palette; the dedicated floor atlas preserves legible stone and grout.
 const bool gothicFloor=!ceiling && !r.outdoor && ((r.kind>=72 && r.kind<=79)||thresholdMasonry);
 glBindTexture(GL_TEXTURE_2D,gothicCeiling?art.basalt:(gothicFloor?(r.kind%3==0?art.cathedralFloorAlt:art.cathedralFloor):(ceiling?(r.kind%3==0?art.ceilingAlt:art.ceiling):(r.kind%3==0?art.floorAlt:art.floor))));
 std::vector<int> ids;for(int i=0;i<n;++i)ids.push_back(i);
 // v2.70: Portal splitting can create consecutive coincident vertices.
 // Remove them only from the surface triangulation, never from the room's
 // collision walls or portal topology. Otherwise an ear can have zero area,
 // leaving a visible hole in the ceiling/floor.
 for(size_t k=0;ids.size()>3 && k<ids.size();){
  const auto a=r.walls[ids[k]].a;
  const auto b=r.walls[ids[(k+1)%ids.size()]].a;
  if(sector::len2(b-a)<1e-12)ids.erase(ids.begin()+((k+1)%ids.size()));
  else ++k;
 }
 double area=0;for(size_t k=0;k<ids.size();++k)
  area+=sector::cross(r.walls[ids[k]].a,r.walls[ids[(k+1)%ids.size()]].a);
 // An effectively zero-area polygon has no valid planar surface to submit.
 if(std::abs(area)<1e-9)return;
 const double sign=area>=0?1.:-1.;
 // v2.59.97: Door splits add collinear wall vertices. They must not stall
 // ear clipping of ordinary floors/ceilings, just as in adaptive vaults.
 bool removedCollinear=true;
 while(removedCollinear && ids.size()>3){
  removedCollinear=false;
  for(size_t k=0;k<ids.size();++k){
   const auto a=r.walls[ids[(k+ids.size()-1)%ids.size()]].a;
   const auto b=r.walls[ids[k]].a;
   const auto c=r.walls[ids[(k+1)%ids.size()]].a;
   const double cross=sector::cross(b-a,c-b);
   const double scale=std::max(1.,std::sqrt(sector::len2(c-a)));
   if(std::abs(cross)<1e-8*scale && sector::dot(b-a,c-b)>=-1e-8){
    ids.erase(ids.begin()+k);removedCollinear=true;break;
   }
  }
 }
 auto emit=[&](int a,int b,int c){auditedBegin(GL_TRIANGLES);for(int i:{a,b,c}){auto p=r.walls[i].a;glTexCoord2d(p.x*.125,p.y*.125);litWallVertex(p,ceiling?r.ceil:r.floorAt(p),
  gothicCeiling?brightness*.91f:brightness,
  gothicCeiling?brightness*.88f:brightness,
  gothicCeiling?brightness*.84f:brightness);v(p,ceiling?r.ceil:r.floorAt(p));}auditedEnd();};
 // Keep per-surface counts so a rejected final triangle is not mistaken
 // for a successfully completed floor or ceiling.
 unsigned planarAccepted=0;
 auto emitChecked=[&](int a,int b,int c){emit(a,b,c);++planarAccepted;};
 bool rejectedFinal=false;
 int guard=0;
 while(ids.size()>3&&guard++<n*n){bool clipped=false;
  for(size_t i=0;i<ids.size();++i){int a=ids[(i+ids.size()-1)%ids.size()],b=ids[i],c=ids[(i+1)%ids.size()];
   auto pa=r.walls[a].a,pb=r.walls[b].a,pc=r.walls[c].a;
   if(sign*sector::cross(pb-pa,pc-pb)<=1e-9)continue;
   bool occupied=false;for(int j:ids){if(j==a||j==b||j==c)continue;auto q=r.walls[j].a;
    double c1=sign*sector::cross(pb-pa,q-pa),c2=sign*sector::cross(pc-pb,q-pb),c3=sign*sector::cross(pa-pc,q-pc);
    // v2.286: Points exactly on an ear edge (common after portal wall
    // splitting) are not inside its triangle. Treating them as occupied
    // can deadlock floor triangulation and leave a visible floor hole.
    // Strict interior still rejects triangles covering another vertex.
    if(c1>1e-9&&c2>1e-9&&c3>1e-9){occupied=true;break;}}
   // v2.288: Reject an ear if its new diagonal crosses another boundary
   // segment. A point-in-triangle test alone cannot detect every invalid
   // diagonal in procedurally split concave rooms.
   if(!occupied){
    for(size_t e=0;e<ids.size();++e){
     const int u=ids[e],w=ids[(e+1)%ids.size()];
     if(u==a||u==c||w==a||w==c)continue;
     const auto pu=r.walls[u].a,pw=r.walls[w].a;
     const double d1=sector::cross(pc-pa,pu-pa),d2=sector::cross(pc-pa,pw-pa);
     const double d3=sector::cross(pw-pu,pa-pu),d4=sector::cross(pw-pu,pc-pu);
     if(((d1>1e-10&&d2< -1e-10)||(d1< -1e-10&&d2>1e-10))&&
        ((d3>1e-10&&d4< -1e-10)||(d3< -1e-10&&d4>1e-10))){occupied=true;break;}
    }
   }
   // v2.289: A diagonal can pass outside a concave room without
   // crossing an edge (for example at a reflex vertex). Verify its
   // midpoint is in the remaining polygon before submitting the ear.
   // Also reject diagonals passing through any other polygon vertex;
   // those create T-junctions and can leave cracks after triangulation.
   if(!occupied){
    const sector::V midpoint=(pa+pc)*.5;
    bool inside=false;
    for(size_t e=0;e<ids.size();++e){
     const auto u=r.walls[ids[e]].a,w=r.walls[ids[(e+1)%ids.size()]].a;
     if((u.y>midpoint.y)!=(w.y>midpoint.y)){
      const double x=u.x+(midpoint.y-u.y)*(w.x-u.x)/(w.y-u.y);
      if(midpoint.x<x)inside=!inside;
     }
     const double edgeLen2=sector::len2(w-u);
     if(edgeLen2>1e-12 && std::abs(sector::cross(w-u,midpoint-u))<1e-9 &&
        sector::dot(midpoint-u,midpoint-w)<=1e-9){occupied=true;break;}
    }
    if(!inside)occupied=true;
    if(!occupied){
     const double diagLen2=sector::len2(pc-pa);
     for(int j:ids){if(j==a||j==c)continue;
      const auto q=r.walls[j].a;
      if(diagLen2>1e-12 && std::abs(sector::cross(pc-pa,q-pa))<1e-9 &&
         sector::dot(q-pa,q-pc)<=1e-9){occupied=true;break;}
     }
    }
   }
   if(occupied)continue;emitChecked(a,b,c);ids.erase(ids.begin()+i);clipped=true;break;
  }if(!clipped)break;
 }
 if(ids.size()==3){
  const auto a=r.walls[ids[0]].a,b=r.walls[ids[1]].a,c=r.walls[ids[2]].a;
  // v2.286: never submit a zero-area final triangle after removing
  // portal-split vertices; emit an actionable diagnostic instead.
  // v2.293: the final ear must retain the original polygon winding.
  // An absolute-area check alone accepts an inverted triangle and can
  // produce a back-facing patch or a false floor/ceiling fill.
  const double signedArea=sign*sector::cross(b-a,c-a);
  if(std::isfinite(signedArea)&&signedArea>1e-10)emitChecked(ids[0],ids[1],ids[2]);
  else {rejectedFinal=true;std::fprintf(stderr,"PLANAR_SURFACE_FINAL_REJECTED: room=%d room_kind=%d surface=%s signed_area=%.9g\n",architectureTrace().owner,r.kind,ceiling?"ceiling":"floor",signedArea);}
 }
 // v2.287: When ordinary planar ear clipping stalls, only recover a
 // strictly convex, non-self-intersecting remainder. Never fan-fill a
 // concave room, since doing so can bridge doors or extend beyond walls.
 if(ids.size()>3){
  bool safe=true;
  for(size_t k=0;k<ids.size();++k){
   const auto a=r.walls[ids[(k+ids.size()-1)%ids.size()]].a;
   const auto b=r.walls[ids[k]].a;
   const auto c=r.walls[ids[(k+1)%ids.size()]].a;
   if(!std::isfinite(a.x)||!std::isfinite(a.y)||
      !std::isfinite(b.x)||!std::isfinite(b.y)||
      !std::isfinite(c.x)||!std::isfinite(c.y)||
      sign*sector::cross(b-a,c-b)<=1e-10){safe=false;break;}
  }
  if(safe){
   for(size_t i=0;i<ids.size()&&safe;++i){
    const auto a=r.walls[ids[i]].a,b=r.walls[ids[(i+1)%ids.size()]].a;
    for(size_t j=i+1;j<ids.size();++j){
     if(j==i+1||(i==0&&j+1==ids.size()))continue;
     const auto c=r.walls[ids[j]].a,d=r.walls[ids[(j+1)%ids.size()]].a;
     const double ab1=sector::cross(b-a,c-a),ab2=sector::cross(b-a,d-a);
     const double cd1=sector::cross(d-c,a-c),cd2=sector::cross(d-c,b-c);
     if(((ab1>1e-10&&ab2< -1e-10)||(ab1< -1e-10&&ab2>1e-10))&&
        ((cd1>1e-10&&cd2< -1e-10)||(cd1< -1e-10&&cd2>1e-10))){safe=false;break;}
    }
   }
  }
  // v2.296: preflight the entire planar recovery fan before emitting any
  // triangles. A single invalid final wedge must not leave a partial fill.
  // This also guards non-finite heights in sloped procedural floors.
  if(safe){
   for(size_t k=1;k+1<ids.size();++k){
    const auto a=r.walls[ids[0]].a;
    const auto b=r.walls[ids[k]].a;
    const auto c=r.walls[ids[k+1]].a;
    const double area=sign*sector::cross(b-a,c-a);
    const double ha=ceiling?r.ceil:r.floorAt(a);
    const double hb=ceiling?r.ceil:r.floorAt(b);
    const double hc=ceiling?r.ceil:r.floorAt(c);
    if(!std::isfinite(area)||area<=1e-10||
       !std::isfinite(ha)||!std::isfinite(hb)||!std::isfinite(hc)){
     safe=false;break;
    }
   }
  }
  if(safe){
   for(size_t k=1;k+1<ids.size();++k)emitChecked(ids[0],ids[k],ids[k+1]);
   static int recovered=0;
   if(recovered++<24)std::fprintf(stderr,"PLANAR_SURFACE_RECOVERED: room_kind=%d surface=%s triangles=%zu\n",r.kind,ceiling?"ceiling":"floor",ids.size()-2);
   ids.clear();
  }
 }
 // A failed final ear leaves three boundary vertices unresolved, not >3.
 // Earlier diagnostics silently missed this class of visible surface hole.
 if(ids.size()>3||rejectedFinal){
  static int planarWarnings=0;
  if(planarWarnings++<96)std::fprintf(stderr,"PLANAR_SURFACE_UNRESOLVED: room=%d surface=%s remaining=%zu room_kind=%d boundary_vertices=%d accepted_triangles=%u final_rejected=%d\n",architectureTrace().owner,ceiling?"ceiling":"floor",ids.size(),r.kind,n,planarAccepted,rejectedFinal?1:0);
 }
 // v2.59.224: broad stone-and-bronze aisle edging on the existing
 // floor. Only solid wall spans receive a band; portals remain unobstructed.
 // The strips sit 0.018 above the floor, avoiding coplanar z-fighting.
 if(!ceiling && !r.outdoor && isGothicMasonryKind(r.kind)){
  glDisable(GL_TEXTURE_2D);
  for(const auto& wall:r.walls){
   if(wall.neighbor>=0)continue;
   const sector::V d=wall.b-wall.a;
   const double length=std::sqrt(sector::len2(d));
   if(length<4.)continue;
   const sector::V inward=roomFacingNormal(r,d);
   const sector::V a=wall.a+d*(.32/length),b=wall.b-d*(.32/length);
   for(int stripe=0;stripe<3;++stripe){
    const double stripeNear=.25+stripe*.17,stripeFar=stripeNear+(stripe==1?.075:.045);
    const sector::V a0=a+inward*stripeNear,b0=b+inward*stripeNear;
    const sector::V a1=a+inward*stripeFar,b1=b+inward*stripeFar;
    if(stripe==1)glColor3f(.67f,.49f,.23f);
    else glColor3f(.19f,.23f,.27f);
    auditedBegin(GL_QUADS);
    v(a0,r.floorAt(a0)+.018);v(b0,r.floorAt(b0)+.018);
    v(b1,r.floorAt(b1)+.018);v(a1,r.floorAt(a1)+.018);
    auditedEnd();
   }
  }
  glEnable(GL_TEXTURE_2D);
 }
 // SurfaceTextureState restores the original GL color and atlas.
}
// v0.74: room-local, distance-attenuated architectural illumination on wall materials.
// This is baked per-vertex color modulation (not dynamic shadow casting).
struct RoomLight { sector::V position; double height; float red,green,blue; };
static std::vector<RoomLight> roomLights;
static void setRoomLights(const sector::Room& r, uint32_t seed) {
 roomLights.clear();
 if(r.outdoor || (r.kind!=72 && r.kind!=73))return;
 const double height=r.ceil-r.floor;
 if(height<5.5)return;
 // Match light origins to the physical luminaire positions in the vault.
 // Using room center and the same bounds-based half-span prevents visible
 // glowing fixtures from illuminating unrelated parts of the chamber.
 double minX=1e9,maxX=-1e9,minY=1e9,maxY=-1e9;
 for(const auto& wall:r.walls){
  if(!std::isfinite(wall.a.x)||!std::isfinite(wall.a.y)||!std::isfinite(wall.b.x)||!std::isfinite(wall.b.y))return;
  minX=std::min(minX,std::min(wall.a.x,wall.b.x));maxX=std::max(maxX,std::max(wall.a.x,wall.b.x));
  minY=std::min(minY,std::min(wall.a.y,wall.b.y));maxY=std::max(maxY,std::max(wall.a.y,wall.b.y));
 }
 if(!(maxX>minX && maxY>minY) || !std::isfinite(height))return;
 const double cx=(minX+maxX)*.5,cy=(minY+maxY)*.5;
 const double ex=(maxX-minX)*.485;
 const auto vault=cathedral::profile(r.ceil,r.floor);
 for(int lamp=0;lamp<2;++lamp){
  const bool cool=lamp==0;
  const double u=cool?-.34:.34;
  const double roof=vault.elevation(u,0.)-.20; // Shared mesh/lamp elevation
  roomLights.push_back({{cx+u*ex,cy},roof-.48,
   cool?.20f:.74f,cool?.34f:.35f,cool?.48f:.19f});
 }
}
std::array<float,3> wallLightColor(sector::V point,double z,float baseR,float baseG,float baseB,bool neutralStone,bool flatWallProbeActive,double wallBottom,double wallTop,double bayU) {
 // v2.15: warm/cool bounce and height-based ambient fill, bounded to avoid washout.
 // v2.167: architectural wall light must be measured in local bay space.
 // World-Z ambient made elevated cathedral corridors artificially brighter
 // than identical ground-level bays and caused visible lighting seams.
 const float wallSpan=std::max(.1f,float(wallTop-wallBottom));
 const float altitude=std::clamp(float((z-wallBottom)/wallSpan),0.f,1.f);
 const float ambient=.48f+.17f*altitude;
 float red=baseR*ambient,green=baseG*ambient,blue=baseB*ambient;
 // Flat-wall isolation must remove BOTH material and colored lamp inputs.
 // Geometry, depth and vertex positions remain identical to normal rendering.
 if(!flatWallProbeActive)for(const auto& light:roomLights){
  const double dx=point.x-light.position.x,dy=point.y-light.position.y,dz=(z-light.height)*.72;
  // v2.62: architectural lights must not saturate stone into green/cyan
  // surfaces. Limit local color contribution while retaining blue/amber pools.
  const float strength=std::min(.45f,cathedral::lightFalloff(dx,dy,dz));
  // Preserve masonry albedo under colored light, including dark joints.
  const float responseR=neutralStone?std::clamp(baseR*1.65f,.12f,1.f):1.f;
  const float responseG=neutralStone?std::clamp(baseG*1.65f,.12f,1.f):1.f;
  const float responseB=neutralStone?std::clamp(baseB*1.65f,.12f,1.f):1.f;
  red+=strength*light.red*.52f*responseR;
  green+=strength*light.green*.52f*responseG;
  blue+=strength*light.blue*.52f*responseB;
 }
 // v2.165: bounded vertical stone relief in the actual opaque wall pass.
 // Recessed mortar at the foot of a Gothic bay and a restrained upper
 // cornice shadow give huge flat walls depth without adding polygons or
 // changing portal/collision geometry. Apply ONLY to cathedral masonry.
 if(neutralStone && !flatWallProbeActive){
  const float localHeight=std::max(.1f,float(wallTop-wallBottom));
  const float relativeHeight=std::clamp(float((z-wallBottom)/localHeight),0.f,1.f);
  const float baseShadow=1.f-.14f*(1.f-std::clamp(relativeHeight/.24f,0.f,1.f));
  const float corniceShadow=1.f-.085f*std::clamp((relativeHeight-.76f)/.24f,0.f,1.f);
  // v2.170: masonry is recessed at both ends of each structural bay.
  // Interpolate the shade across existing bounded tessellation, avoiding
  // additional faces that might obstruct doors or z-fight with vaults.
  const float edgeDistance=std::min(float(bayU),1.f-float(bayU));
  const float edgeShadow=1.f-.095f*(1.f-std::clamp(edgeDistance/.17f,0.f,1.f));
  // v2.179: two shallow horizontal string courses and a recessed central
  // wall field give monumental bays a readable silhouette at gameplay scale.
  // These are vertex-color relief only: no coplanar masonry or portal blockers.
  const float lowerCourse=std::clamp(std::abs(relativeHeight-.32f)/.045f,0.f,1.f);
  const float upperCourse=std::clamp(std::abs(relativeHeight-.69f)/.045f,0.f,1.f);
  const float courseRelief=1.f+.075f*(1.f-lowerCourse)+.06f*(1.f-upperCourse);
  // v2.180: each four-metre structural bay gets a recessed pointed
  // blind-arch field framed by lighter vertical pilasters. Use only vertex
  // colors on the existing opaque wall: no overlapping polygons, no portal
  // obstruction and no extra collision. The arch narrows continuously toward
  // its apex, so it remains legible on high cathedral walls.
  const float bayCenter=std::abs(float(bayU)-.5f)*2.f;
  const float archHeight=std::clamp((relativeHeight-.39f)/.43f,0.f,1.f);
  const float archHalfWidth=.70f*(1.f-archHeight)+.075f*archHeight;
  const float archInside=1.f-std::clamp((bayCenter-archHalfWidth)/.085f,0.f,1.f);
  const float archVertical=std::clamp((relativeHeight-.36f)/.055f,0.f,1.f)*
                           (1.f-std::clamp((relativeHeight-.83f)/.055f,0.f,1.f));
  const float blindArchRecess=1.f-.16f*archInside*archVertical;
  const float pilasterDistance=std::abs(bayCenter-.82f);
  const float pilasterHighlight=1.f+.085f*(1.f-std::clamp(pilasterDistance/.12f,0.f,1.f));
  const float centralRecess=1.f-.035f*std::clamp((relativeHeight-.37f)/.045f,0.f,1.f)*
                              (1.f-std::clamp((relativeHeight-.64f)/.045f,0.f,1.f));
  const float stoneRelief=baseShadow*corniceShadow*edgeShadow*courseRelief*
                          centralRecess*blindArchRecess*pilasterHighlight;
  red*=stoneRelief;green*=stoneRelief;blue*=stoneRelief;
 }
 // v2.153: Gothic basalt must not become green from additive colored lamps.
 // Keep colored pools but bound the green channel against the stone's red
 // channel; industrial walls and all non-wall architectural lights are unchanged.
 if(neutralStone)green=std::min(green,red*1.04f+.015f);
 return {std::min(1.f,red),std::min(1.f,green),std::min(1.f,blue)};
}
void litWallVertex(sector::V point,double z,float baseR,float baseG,float baseB,bool neutralStone,bool flatWallProbeActive,double wallBottom,double wallTop,double bayU){
 const auto color=wallLightColor(point,z,baseR,baseG,baseB,neutralStone,flatWallProbeActive,wallBottom,wallTop,bayU);
 glColor3f(color[0],color[1],color[2]);
}
// Every wall cell shares corner lighting with its neighbours. Keep only the
// two live columns, scoped to this wall/draw so a new room, seed, probe or
// light change can never reuse stale samples. A stamp rejects previous columns.
class WallLightingGridCache {
 struct Sample {size_t column=static_cast<size_t>(-1);std::array<float,3> color{};};
 // Current height cuts: at most 13 regular + 18 relief samples. The fallback
 // preserves correctness if a future tessellator uses more than 32 rows.
 std::array<std::array<Sample,32>,2> columns_{};
public:
 template<class Shade>
 std::array<float,3> sample(size_t column,size_t row,bool reference,Shade&& shade){
  if(reference||row>=columns_[0].size())return shade();
  auto& value=columns_[column%2][row];
  if(value.column!=column){value.color=shade();value.column=column;}
  return value.color;
 }
};
// A bounded CPU mesh cache for exact, immutable wall inputs. No GL resource
// lifetime is involved: audit, colors and vertices still stream in the original
// order. Doors or room-light changes naturally use a different exact key.
// Store position and texture coordinates in contiguous GL order. Immediate
// replay reconstructs the original world coordinates for the audit path.
struct WallMeshVertex {
 std::array<double,3> position{};
 std::array<double,2> uv{};
 std::array<float,3> color{};
 WallMeshVertex()=default;
 WallMeshVertex(sector::V p,double z,double u,double v,std::array<float,3> rgb)
  :position{p.x,z,-p.y},uv{u,v},color(rgb){}
};
using WallMeshKey=std::vector<std::uint64_t>;
WallMeshKey wallMeshKey(sector::V a,sector::V b,double lowA,double lowB,double hiA,double hiB,
                       bool basalt,bool flat,float r,float g,float bl,
                       const std::vector<double>& xs,const std::vector<double>& ys){
 WallMeshKey key;key.reserve(17+xs.size()+ys.size()+6*roomLights.size());
 const auto append=[&](double value){key.push_back(std::bit_cast<std::uint64_t>(value));};
 for(double value:{a.x,a.y,b.x,b.y,lowA,lowB,hiA,hiB,double(r),double(g),double(bl)})append(value);
 key.push_back(basalt);key.push_back(flat);
 key.push_back(xs.size());for(double value:xs)append(value);
 key.push_back(ys.size());for(double value:ys)append(value);
 key.push_back(roomLights.size());
 for(const auto& light:roomLights){
  for(double value:{light.position.x,light.position.y,light.height,double(light.red),double(light.green),double(light.blue)})append(value);
 }
 return key;
}
class StaticWallMeshCache {
 struct Hash {
  size_t operator()(const WallMeshKey& key) const noexcept {
   size_t hash=0;for(auto value:key)hash^=std::hash<std::uint64_t>{}(value)+size_t(0x9e3779b9)+(hash<<6)+(hash>>2);
   return hash;
  }
 };
 std::unordered_map<WallMeshKey,std::vector<WallMeshVertex>,Hash> meshes_;
 size_t vertices_=0,maxVertices_,maxEntries_;
 std::uint32_t factory_=0,level_=0;bool hasLevel_=false;
public:
 size_t hits=0,builds=0;
 explicit StaticWallMeshCache(size_t vertices=1000000,size_t entries=8192):maxVertices_(vertices),maxEntries_(entries){}
 void beginLevel(std::uint32_t factory,std::uint32_t level){
  if(hasLevel_&&factory==factory_&&level==level_)return;
  meshes_.clear();vertices_=hits=builds=0;factory_=factory;level_=level;hasLevel_=true;
 }
 bool canReserve(size_t count) const {return meshes_.size()<maxEntries_&&count<=maxVertices_-vertices_;}
 const std::vector<WallMeshVertex>* find(const WallMeshKey& key){
  const auto it=meshes_.find(key);if(it==meshes_.end())return nullptr;
  ++hits;return &it->second;
 }
 void retain(WallMeshKey key,std::vector<WallMeshVertex> mesh){
  if(mesh.empty()||!canReserve(mesh.capacity()))return;
  const auto count=mesh.capacity();const auto result=meshes_.emplace(std::move(key),std::move(mesh));
  if(result.second){vertices_+=count;++builds;}
 }
 size_t vertices()const{return vertices_;}
};
StaticWallMeshCache staticWallMeshes;
// Independent budget: at most 32 full 32x32 canopies. Never evict wall meshes.
StaticWallMeshCache staticCanopies(32*4096,32);
// v2.59.97: record WHO emitted each complete wall surface, not just raw
// decoration vertices. This captures opaque backing, portal spandrels and
// frames, including geometry that previously escaped architecture tracing.
// Enabled only with RETRO_FPS_WALL_AUDIT=1. One CSV row per wallQuad call.
struct WallAudit {
 struct SubmittedBand { int room,wall; sector::V a,b; double lowA,lowB,highA,highB; };
 std::vector<SubmittedBand> submitted;
 bool enabled=false;
 int room=-1,wall=-1,neighbor=-1;
 const char* role="unclassified";
 bool gothicContext=false;
 size_t rows=0;
 std::ofstream out;
 WallAudit(){const char* e=std::getenv("RETRO_FPS_WALL_AUDIT");enabled=e&&std::string(e)=="1";
  if(enabled){std::filesystem::create_directories("reports");
   out.open("reports/sector_wall_surfaces.csv",std::ios::trunc);
   if(out)out<<"room,wall,neighbor,role,ax,ay,bx,by,low_a,low_b,high_a,high_b,material,width,max_height,suspect_tall,gothic_context,effective_texture,uv_axis,uv_start,uv_end\n";
   else enabled=false;}}
 void emit(sector::V a,sector::V b,double loA,double loB,double hiA,double hiB,int material){
  if(!enabled||rows>=250000)return;
  const double width=std::sqrt(sector::len2(b-a));
  const double height=std::max(hiA-loA,hiB-loB);
  submitted.push_back({room,wall,a,b,loA,loB,hiA,hiB});
  out<<room<<','<<wall<<','<<neighbor<<','<<role<<','<<a.x<<','<<a.y<<','<<b.x<<','<<b.y<<','
     <<loA<<','<<loB<<','<<hiA<<','<<hiB<<','<<material<<','<<width<<','<<height<<','
     <<(width>=.8&&height>=3.0?1:0)<<','<<(gothicContext?1:0)<<','
     <<(gothicContext||material==6?"basalt":(material==7?"metal":"wall"));
  // v2.132: Record the exact horizontal mapping selected by wallQuad.
  // A material label alone cannot distinguish a UV seam from a bad texture.
  const bool stone=gothicContext||material==6;
  // v2.150: mirror wallQuad's canonical world-tangent projection exactly.
  // The earlier diagnostic still reported the retired dominant-axis mapping,
  // making diagonal-wall UV reports misleading despite correct rendering.
  const sector::V delta=b-a;
  const bool canonicalForward=delta.x>0 || (delta.x==0 && delta.y>=0);
  const double sign=canonicalForward?1.0:-1.0;
  const sector::V tangent=width>1e-9?
    sector::V{delta.x*sign/width,delta.y*sign/width}:sector::V{1.0,0.0};
  const double start=stone?(a.x*tangent.x+a.y*tangent.y)*.32:0.0;
  const double end=stone?(b.x*tangent.x+b.y*tangent.y)*.32:width*.32;
  out<<','<<(stone?"world_tangent":"local")<<','<<start<<','<<end<<'\n';++rows;
 }
};
WallAudit& wallAudit(){static WallAudit a;return a;}
struct WallAuditScope {
 int oldRoom,oldWall,oldNeighbor;const char* oldRole;
 WallAuditScope(int room,int wall,int neighbor,const char* role){auto& a=wallAudit();
  oldRoom=a.room;oldWall=a.wall;oldNeighbor=a.neighbor;oldRole=a.role;
  a.room=room;a.wall=wall;a.neighbor=neighbor;a.role=role;}
 ~WallAuditScope(){auto& a=wallAudit();a.room=oldRoom;a.wall=oldWall;a.neighbor=oldNeighbor;a.role=oldRole;}
};
// Material ownership follows the room currently being submitted. Cathedral
// masonry must not inherit seed-dependent industrial wall atlases.
bool gothicMasonryRoom=false;
static bool isGothicMasonryKind(int kind){return kind>=72 && kind<=79;}
// v2.187: The v2.186 Windows A/B capture showed that disabling the ordinary
// wall atlas removed nearly all green pixels (unlike basalt/metal isolation).
// Keep factory materials intact outside Gothic camera views. At a cathedral
// doorway, render ordinary walls seen beyond the threshold with neutral
// masonry instead of the procedural green factory palette. This is a visual
// material continuity policy, not a portal/collision geometry modification.
static bool cathedralViewWallContinuity=false;
// GPU submission is deliberately separate from the CPU wall-cache model.
bool cachedWallArraysEnabled(){
 static const bool enabled=[](){const char* value=std::getenv("RETRO_FPS_CACHED_WALL_ARRAYS");
  return value&&std::strcmp(value,"1")==0;}();
 return enabled;
}
std::uint64_t cachedWallArrayBatches=0;
std::uint64_t cachedWallArrayVertices=0;
bool trySubmitCachedWallArray(const std::vector<WallMeshVertex>& mesh){
 // Never replace audited vertex emission or the reference path. These
 // compatibility-profile client arrays require no GPU resource lifetime.
 if(!cachedWallArraysEnabled()||referenceDraw||architectureTrace().enabled||
    primitiveAudit().enabled||activeGeometryProbe()||surfaceOwnerProbe()||
    mesh.empty()||mesh.size()%4||mesh.size()>size_t(std::numeric_limits<GLsizei>::max()))
  return false;
 const auto& first=mesh.front();
 glPushClientAttrib(GL_CLIENT_VERTEX_ARRAY_BIT);
 glEnableClientState(GL_VERTEX_ARRAY);
 glEnableClientState(GL_TEXTURE_COORD_ARRAY);
 glEnableClientState(GL_COLOR_ARRAY);
 glVertexPointer(3,GL_DOUBLE,sizeof(WallMeshVertex),first.position.data());
 glTexCoordPointer(2,GL_DOUBLE,sizeof(WallMeshVertex),first.uv.data());
 glColorPointer(3,GL_FLOAT,sizeof(WallMeshVertex),first.color.data());
 glDrawArrays(GL_QUADS,0,static_cast<GLsizei>(mesh.size()));
 glPopClientAttrib();
 // Array draws leave current color/UV unspecified. Restore the exact
 // post-immediate-mode values before the caller restores wall GL state.
 const auto& last=mesh.back();
 glColor3f(last.color[0],last.color[1],last.color[2]);
 glTexCoord2d(last.uv[0],last.uv[1]);
 ++frameRenderCounters.submissions;
 if(submittingArchitecture())frameRenderCounters.architecturalPrimitives+=mesh.size()/4;
 ++cachedWallArrayBatches;
 cachedWallArrayVertices+=mesh.size();
 return true;
}
// END_CACHED_WALL_ARRAY_SUBMISSION
// Optional GPU storage for static wall meshes.
constexpr std::size_t wallVboMaxBytes=64u*1024u*1024u;
constexpr std::size_t wallVboMaxEntries=8192u;
bool canReserveWallVbo(std::size_t vertices,std::size_t usedBytes,std::size_t entries){
 return vertices>0 && vertices%4==0 && entries<wallVboMaxEntries &&
        usedBytes<=wallVboMaxBytes &&
        vertices<=(wallVboMaxBytes-usedBytes)/sizeof(WallMeshVertex) &&
        vertices<=static_cast<std::size_t>(std::numeric_limits<GLsizei>::max());
}
// Explicit lifetime: callers must release buffers while their GL context is current.
class WallVboStorage {
 using Delete=void (APIENTRY *)(GLsizei,const GLuint*);
 Delete deleteBuffers_=nullptr;
 using Bind=void (APIENTRY *)(GLenum,GLuint);
 Bind bindBuffer_=nullptr;
 std::unordered_map<GLuint,std::size_t> allocations_;
 std::map<WallMeshKey,GLuint> resident_;
 std::size_t keyBytes_=0;
 std::uint32_t factory_=0,level_=0;
 bool failed_=false;
 std::size_t bytes_=0;
public:
 WallVboStorage()=default;
 WallVboStorage(const WallVboStorage&)=delete;
 WallVboStorage& operator=(const WallVboStorage&)=delete;
 bool canReserve(std::size_t vertices)const{
  return canReserveWallVbo(vertices,bytes_,allocations_.size());
 }
 bool retain(GLuint name,std::size_t vertices){
  if(!name||!canReserve(vertices))return false;
  const auto bytes=vertices*sizeof(WallMeshVertex);
  if(!allocations_.emplace(name,bytes).second)return false;
  bytes_+=bytes;return true;
 }
 void releaseAll(){
  for(const auto& entry:allocations_)deleteBuffers_(1,&entry.first);
  allocations_.clear();resident_.clear();bytes_=keyBytes_=0;failed_=false;
  deleteBuffers_=nullptr;bindBuffer_=nullptr;
 }
 void beginLevel(std::uint32_t factory,std::uint32_t level){
  if(factory_==factory&&level_==level)return;
  releaseAll();factory_=factory;level_=level;
 }
 GLuint upload(const std::vector<WallMeshVertex>& mesh){
  if(!canReserve(mesh.size()))return 0;
  using Gen=void (APIENTRY *)(GLsizei,GLuint*);
  using Bind=void (APIENTRY *)(GLenum,GLuint);
  using Data=void (APIENTRY *)(GLenum,std::ptrdiff_t,const void*,GLenum);
  const auto gen=reinterpret_cast<Gen>(SDL_GL_GetProcAddress("glGenBuffers"));
  const auto bind=reinterpret_cast<Bind>(SDL_GL_GetProcAddress("glBindBuffer"));
  const auto data=reinterpret_cast<Data>(SDL_GL_GetProcAddress("glBufferData"));
  const auto del=reinterpret_cast<Delete>(SDL_GL_GetProcAddress("glDeleteBuffers"));
  if(!gen||!bind||!data||!del||glGetError()!=GL_NO_ERROR)return 0;
  GLint previous=0;glGetIntegerv(0x8894,&previous);
  if(glGetError()!=GL_NO_ERROR)return 0;
  GLuint name=0;gen(1,&name);
  bool ok=glGetError()==GL_NO_ERROR&&name!=0;
  if(ok){bind(0x8892,name);ok=glGetError()==GL_NO_ERROR;}
  if(ok){data(0x8892,static_cast<std::ptrdiff_t>(mesh.size()*sizeof(WallMeshVertex)),mesh.data(),0x88E4);ok=glGetError()==GL_NO_ERROR;}
  bind(0x8892,static_cast<GLuint>(previous));
  if(glGetError()!=GL_NO_ERROR)ok=false;
  if(ok){try{if(retain(name,mesh.size())){deleteBuffers_=del;return name;}}catch(...){}}
  if(name)del(1,&name);
  return 0;
 }
 // Draw a registered buffer with the same interleaved layout as CPU arrays.
 bool draw(GLuint name,std::size_t count){
  if(!count||count%4||count>static_cast<std::size_t>(std::numeric_limits<GLsizei>::max()))return false;
  const auto found=allocations_.find(name);
  if(found==allocations_.end()||found->second/sizeof(WallMeshVertex)!=count)return false;
  if(!bindBuffer_)bindBuffer_=reinterpret_cast<Bind>(SDL_GL_GetProcAddress("glBindBuffer"));
  const auto bind=bindBuffer_;
  if(!bind||glGetError()!=GL_NO_ERROR)return false;
  GLint previous=0;glGetIntegerv(0x8894,&previous);
  if(glGetError()!=GL_NO_ERROR)return false;
  glPushClientAttrib(GL_CLIENT_VERTEX_ARRAY_BIT);
  if(glGetError()!=GL_NO_ERROR)return false;
  bind(0x8892,name);
  glEnableClientState(GL_VERTEX_ARRAY);
  glEnableClientState(GL_TEXTURE_COORD_ARRAY);
  glEnableClientState(GL_COLOR_ARRAY);
  glVertexPointer(3,GL_DOUBLE,sizeof(WallMeshVertex),reinterpret_cast<const void*>(offsetof(WallMeshVertex,position)));
  glTexCoordPointer(2,GL_DOUBLE,sizeof(WallMeshVertex),reinterpret_cast<const void*>(offsetof(WallMeshVertex,uv)));
  glColorPointer(3,GL_FLOAT,sizeof(WallMeshVertex),reinterpret_cast<const void*>(offsetof(WallMeshVertex,color)));
  bool ok=glGetError()==GL_NO_ERROR;
  if(ok){glDrawArrays(GL_QUADS,0,static_cast<GLsizei>(count));ok=glGetError()==GL_NO_ERROR;}
  glPopClientAttrib();bind(0x8892,static_cast<GLuint>(previous));
  return ok;
 }
 // Use exactly the CPU cache key. No per-frame vertex hashing or shadow mesh.
 std::uint64_t hits=0,uploaded=0,batches=0,fallbacks=0;
 bool submit(const WallMeshKey& key,const std::vector<WallMeshVertex>& mesh){
  if(failed_)return false;
  auto it=resident_.find(key);
  const bool hit=it!=resident_.end();
  if(!hit){
   constexpr std::size_t maxKeyBytes=8u*1024u*1024u;
   if(!canReserve(mesh.size())||key.size()>(maxKeyBytes-keyBytes_)/sizeof(std::uint64_t))return false;
   try{it=resident_.emplace(key,0).first;}catch(...){failed_=true;return false;}
   it->second=upload(mesh);
   if(!it->second){resident_.erase(it);failed_=true;return false;}
   keyBytes_+=key.size()*sizeof(std::uint64_t);
   uploaded+=mesh.size()*sizeof(WallMeshVertex);
  }
  if(!draw(it->second,mesh.size())){failed_=true;return false;}
  if(hit)++hits;
  ++batches;return true;
 }
 std::size_t count()const{return allocations_.size();}
};
WallVboStorage wallBuffers;
bool wallVboEnabled(){
 static const bool enabled=[](){const char* value=std::getenv("RETRO_FPS_WALL_VBO");
  return value&&std::strcmp(value,"1")==0;}();
 return enabled;
}
struct WallBufferScope {
 ~WallBufferScope(){wallBuffers.releaseAll();}
};
bool trySubmitWallVbo(const WallMeshKey& key,const std::vector<WallMeshVertex>& mesh){
 if(!wallVboEnabled()||referenceDraw||architectureTrace().enabled||
    primitiveAudit().enabled||activeGeometryProbe()||surfaceOwnerProbe())return false;
 if(!wallBuffers.submit(key,mesh)){++wallBuffers.fallbacks;return false;}
 const auto& last=mesh.back();
 glColor3f(last.color[0],last.color[1],last.color[2]);
 glTexCoord2d(last.uv[0],last.uv[1]);
 ++frameRenderCounters.submissions;
 if(submittingArchitecture())frameRenderCounters.architecturalPrimitives+=mesh.size()/4;
 return true;
}
void reportWallVboCapability(){
 const char* enabled=std::getenv("RETRO_FPS_WALL_VBO_PROBE");
 if(!enabled||std::strcmp(enabled,"1")!=0)return;
 using Gen=void (APIENTRY *)(GLsizei,GLuint*);
 using Bind=void (APIENTRY *)(GLenum,GLuint);
 using Data=void (APIENTRY *)(GLenum,std::ptrdiff_t,const void*,GLenum);
 using Delete=void (APIENTRY *)(GLsizei,const GLuint*);
 const auto gen=reinterpret_cast<Gen>(SDL_GL_GetProcAddress("glGenBuffers"));
 const auto bind=reinterpret_cast<Bind>(SDL_GL_GetProcAddress("glBindBuffer"));
 const auto data=reinterpret_cast<Data>(SDL_GL_GetProcAddress("glBufferData"));
 const auto del=reinterpret_cast<Delete>(SDL_GL_GetProcAddress("glDeleteBuffers"));
 if(!gen||!bind||!data||!del){
  std::fprintf(stderr,"WALL_VBO_CAPABILITY: entry_points=unavailable\n");return;
 }
 constexpr GLenum arrayBuffer=0x8892,arrayBinding=0x8894,staticDraw=0x88E4;
 GLint previous=0;
 if(glGetError()!=GL_NO_ERROR){std::fprintf(stderr,"WALL_VBO_CAPABILITY: preexisting_error\n");return;}
 glGetIntegerv(arrayBinding,&previous);
 if(glGetError()!=GL_NO_ERROR){std::fprintf(stderr,"WALL_VBO_CAPABILITY: binding_query_failed\n");return;}
 GLuint buffer=0;gen(1,&buffer);
 bool ok=glGetError()==GL_NO_ERROR&&buffer!=0;
 if(ok){
  bind(arrayBuffer,buffer);
  ok=glGetError()==GL_NO_ERROR;
  if(ok){const float sample[3]={1.25f,-2.5f,3.75f};
   data(arrayBuffer,sizeof(sample),sample,staticDraw);
   ok=glGetError()==GL_NO_ERROR;
   if(ok){
    using GetParameter=void (APIENTRY *)(GLenum,GLenum,GLint*);
    const auto getParameter=reinterpret_cast<GetParameter>(SDL_GL_GetProcAddress("glGetBufferParameteriv"));
    GLint actualSize=0;
    if(getParameter){getParameter(arrayBuffer,0x8764,&actualSize);
     ok=glGetError()==GL_NO_ERROR&&actualSize==static_cast<GLint>(sizeof(sample)); if(ok){ using Read=void (APIENTRY *)(GLenum,std::ptrdiff_t,std::ptrdiff_t,void*); const auto read=reinterpret_cast<Read>(SDL_GL_GetProcAddress("glGetBufferSubData")); float returned[3]={1.f,1.f,1.f}; if(read){read(arrayBuffer,0,sizeof(returned),returned);ok=glGetError()==GL_NO_ERROR&&std::memcmp(sample,returned,sizeof(sample))==0;}else ok=false; }}
    else ok=false;
   }
  }
 }
 bind(arrayBuffer,static_cast<GLuint>(previous));
 if(glGetError()!=GL_NO_ERROR)ok=false;
 if(buffer){del(1,&buffer);if(glGetError()!=GL_NO_ERROR)ok=false;}
 std::fprintf(stderr,"WALL_VBO_CAPABILITY: entry_points=available allocation=%s\n",ok?"passed":"failed");
}
void wallQuad(sector::V a,sector::V b,double lowA,double lowB,double hiA,double hiB,int mat,const Art& art){
 // Ensure a wall's material is rendered with a texture even if an earlier
 // decorative pass left GL_TEXTURE_2D disabled. Previously glBindTexture alone
 // did not restore the enable state, producing featureless pale wall surfaces.
 // Reject invalid procedural wall geometry BEFORE modifying GL state.
 // NaN/Inf endpoints and height values otherwise reach texture and depth
 // submission and can contaminate neighboring portal coverage.
 if(!std::isfinite(a.x)||!std::isfinite(a.y)||
    !std::isfinite(b.x)||!std::isfinite(b.y)||
    !std::isfinite(lowA)||!std::isfinite(lowB)||
    !std::isfinite(hiA)||!std::isfinite(hiB)||
    sector::len2(b-a)<1e-10 ||
    (hiA<=lowA+1e-6 && hiB<=lowB+1e-6))return;
 // v2.103: Clip against a strictly positive visible-height plane. The old
 // interpolation clipped to minFaceHeight itself, producing an almost-flat
 // edge whose floating-point rounding could still invert the submitted face.
 // Clip at a slightly higher threshold, then reject any nonpositive remainder.
 constexpr double minFaceHeight=1e-5;
 constexpr double clippingHeight=2e-5;
 const double leftHeight=hiA-lowA,rightHeight=hiB-lowB;
 if(leftHeight<=minFaceHeight && rightHeight<=minFaceHeight)return;
 if(leftHeight<=minFaceHeight || rightHeight<=minFaceHeight){
  const double denominator=rightHeight-leftHeight;
  if(!std::isfinite(denominator)||std::abs(denominator)<1e-12)return;
  const double t=std::clamp((clippingHeight-leftHeight)/denominator,0.0,1.0);
  const sector::V cut=a+(b-a)*t;
  const double cutLow=lowA+(lowB-lowA)*t;
  const double cutHigh=hiA+(hiB-hiA)*t;
  if(leftHeight<=minFaceHeight){a=cut;lowA=cutLow;hiA=cutHigh;}
  else {b=cut;lowB=cutLow;hiB=cutHigh;}
 }
 if(sector::len2(b-a)<1e-10 || hiA<=lowA || hiB<=lowB)return;
 // v2.177: reject near-zero clipped faces, not merely inverted faces.
 // These nearly invisible slivers can still write depth and hide the
 // actual portal seam behind them in the fixed-function renderer.
 if(std::min(hiA-lowA,hiB-lowB)<minFaceHeight*.5)return;
 // Clamp numerical noise without turning an inverted face into a polygon.
 hiA=std::max(hiA,lowA+minFaceHeight);
 hiB=std::max(hiB,lowB+minFaceHeight);
 // Wall rendering is called between several independent cathedral passes.
 // Preserve both the texture binding and enable state: binding a texture does
 // not enable texturing, and leaving basalt bound can recolor later geometry.
 struct WallTextureState {
  GLboolean enabled=GL_FALSE;
  GLint binding=0;
  GLfloat color[4]={1.f,1.f,1.f,1.f};
  // v2.158: walls are opaque. Earlier decorative/portal passes can leave
  // blend, alpha-test or a non-modulating texture environment enabled.
  // BindTexture does not reset any of those fixed-function states. Snapshot
  // and restore them so this repair cannot change later passes or the HUD.
  GLboolean blend=GL_FALSE,alphaTest=GL_FALSE,depthTest=GL_FALSE,depthWrite=GL_TRUE,fog=GL_FALSE;
  GLint depthFunction=GL_LEQUAL;
  GLint textureEnv=GL_MODULATE;
  // The fixed-function texture environment has extra combine parameters that
  // survive glTexEnvi(GL_TEXTURE_ENV_MODE, GL_MODULATE). Restore them too.
  GLint combineRGB=GL_MODULATE,source0RGB=GL_TEXTURE,source1RGB=GL_PREVIOUS;
  WallTextureState(){
   enabled=glIsEnabled(GL_TEXTURE_2D);
   blend=glIsEnabled(GL_BLEND);
   alphaTest=glIsEnabled(GL_ALPHA_TEST);
   depthTest=glIsEnabled(GL_DEPTH_TEST);
   fog=glIsEnabled(GL_FOG);
   glGetIntegerv(GL_DEPTH_FUNC,&depthFunction);
   glGetBooleanv(GL_DEPTH_WRITEMASK,&depthWrite);
   glGetIntegerv(GL_TEXTURE_BINDING_2D,&binding);
   glGetTexEnviv(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,&textureEnv);
   glGetTexEnviv(GL_TEXTURE_ENV,GL_COMBINE_RGB,&combineRGB);
   glGetTexEnviv(GL_TEXTURE_ENV,GL_SOURCE0_RGB,&source0RGB);
   glGetTexEnviv(GL_TEXTURE_ENV,GL_SOURCE1_RGB,&source1RGB);
   glGetFloatv(GL_CURRENT_COLOR,color);
   glDisable(GL_BLEND);
   glDisable(GL_ALPHA_TEST);
   glEnable(GL_DEPTH_TEST);
   glDepthFunc(GL_LEQUAL);
   glDepthMask(GL_TRUE);
   glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
  }
  ~WallTextureState(){
   glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(binding));
   glTexEnvi(GL_TEXTURE_ENV,GL_COMBINE_RGB,combineRGB);
   glTexEnvi(GL_TEXTURE_ENV,GL_SOURCE0_RGB,source0RGB);
   glTexEnvi(GL_TEXTURE_ENV,GL_SOURCE1_RGB,source1RGB);
   glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,textureEnv);
   if(enabled)glEnable(GL_TEXTURE_2D);else glDisable(GL_TEXTURE_2D);
   if(blend)glEnable(GL_BLEND);else glDisable(GL_BLEND);
   if(alphaTest)glEnable(GL_ALPHA_TEST);else glDisable(GL_ALPHA_TEST);
   if(depthTest)glEnable(GL_DEPTH_TEST);else glDisable(GL_DEPTH_TEST);
   if(fog)glEnable(GL_FOG);else glDisable(GL_FOG);
   glDepthFunc(depthFunction);
   glDepthMask(depthWrite);
   glColor4fv(color);
  }
 } wallTextureState;
 glEnable(GL_TEXTURE_2D);
 if(activeGeometryProbe()==1)glDisable(GL_TEXTURE_2D);
 wallAudit().gothicContext=gothicMasonryRoom;
 wallAudit().emit(a,b,lowA,lowB,hiA,hiB,mat);
 // v2.147 capture evidence: room 27 had 267 solid/portal basalt
 // submissions and ZERO effective metal submissions. The remaining green
 // pixels therefore cannot be attributed to an exposed metal texture on
 // those audited walls; keep the material fix targeted, not speculative.
 // v2.130: the audit now records effective texture ownership, not just raw
 // procedural material IDs. This distinguishes a metal-tagged wall that was
 // correctly overridden to Gothic basalt from a truly exposed metal wall.
 // Cathedral-only material IDs: 6 = dark basalt, 7 = oxidized metal.
 // v2.108: Gothic portal walls must not retain oxidized-metal panels.
 // The old mat!=7 exception let bright green factory metal survive the
 // cathedral masonry override, including at validated cathedral connections.
 // Preserve metal elsewhere in procedurally generated industrial rooms.
 // v2.155: A cathedral masonry pass must never inherit a random factory
 // atlas, including wall materials introduced by procedural regeneration.
 // This remains a wall-local decision; non-Gothic factory rooms are unchanged.
 const bool basalt=gothicMasonryRoom || mat==6;
 const bool metal=mat==7 && !gothicMasonryRoom;
 // v2.177: normalize signed procedural material IDs before atlas/tint
 // selection. C++ negative remainder otherwise yields an invalid tint and
 // inconsistent texture selection at generated room boundaries.
 const int materialVariant=((mat%3)+3)%3;
 const float tint=.07f*materialVariant;
 const float r=basalt?.92f:(metal?.94f:.82f+tint);
 const float g=basalt?.92f:(metal?.94f:.80f+tint);
 const float bl=basalt?.94f:(metal?.96f:.78f+tint);
 // v2.179: report wall material ownership with the emitted vertex-color
 // baseline, not only its texture name. This is diagnostic metadata only.
 // Basalt base channels are neutral; green elsewhere needs another source.
 if(wallAudit().enabled && wallAudit().rows==1 && basalt)
  std::fprintf(stderr,"GOTHIC_WALL_BASE_COLOR: basalt=1 rgb=%.3f,%.3f,%.3f (pre-lighting)\n",r,g,bl);
 // Diagnostic A/B: retain geometry, UVs, depth, and lighting while replacing
 // ONLY the wall texture with a flat neutral sample. Unlike hiding the solid
 // wall pass, this preserves occlusion and identifies texture contribution.
 // Opt in via RETRO_FPS_NEUTRAL_WALL_PROBE=1; never changes normal gameplay.
 static const bool neutralWallProbe=[](){const char* v=std::getenv("RETRO_FPS_NEUTRAL_WALL_PROBE");return v && std::strcmp(v,"1")==0;}();
 const bool neutralizeWallTexture=neutralWallProbe && basalt;
 // v2.186: Isolate the TWO non-cathedral atlas families separately. The
 // v2.185 capture proved neutralizing basalt does not remove the green,
 // while the flat-wall probe changed occlusion/vertex colors simultaneously.
 // Those observations do NOT identify which surface produced the green.
 // Preserve depth, geometry, lighting and all wall colors for each probe.
 static const int materialProbe=[](){const char* v=std::getenv("RETRO_FPS_WALL_MATERIAL_PROBE");
  if(!v)return 0;return std::strcmp(v,"metal")==0?1:(std::strcmp(v,"ordinary")==0?2:0);}();
 const bool isolateMaterial=(materialProbe==1 && metal)||(materialProbe==2 && !basalt && !metal);
 // Debug escape hatch permits an exact original-material comparison.
 static const bool legacyOrdinaryAtlas=[](){const char* v=std::getenv("RETRO_FPS_LEGACY_CATHEDRAL_ORDINARY_WALLS");return v && std::strcmp(v,"1")==0;}();
 const bool cathedralThresholdMasonry=cathedralViewWallContinuity && !basalt && !metal && !legacyOrdinaryAtlas;


 // v2.163: isolate wall vertex colors from all procedural textures without
 // removing walls or changing occlusion. Diagnostic only, off in normal play.
 static const bool flatWallProbe=[](){const char* v=std::getenv("RETRO_FPS_FLAT_WALL_PROBE");return v && std::strcmp(v,"1")==0;}();
 // v2.187: preserve depth, UVs and vertex lighting; replace only the
 // proven green-producing ordinary atlas on Gothic-view threshold walls.
 glBindTexture(GL_TEXTURE_2D,(basalt || cathedralThresholdMasonry)?art.basalt:(metal?art.metal:((materialVariant==0)?art.wallAlt:art.wall)));
 if(neutralizeWallTexture || flatWallProbe || isolateMaterial)glDisable(GL_TEXTURE_2D);
 // v2.167: the flat probe must also remove distance fog; otherwise fog
 // color is incorrectly attributed to the wall's neutralized vertex color.
 if(flatWallProbe)glDisable(GL_FOG);
 // Tessellate the lit surface so cyan/amber pools fall off across the wall,
 // rather than interpolating across one enormous four-corner quad.
 // Subdivision changes visual shading only: collision/portals remain untouched.
 const bool oldProbeWall=probeWallColor;probeWallColor=true;
 const double length=std::sqrt(sector::len2(b-a));
 // v2.169: keep cathedral masonry tessellated across wide bays even
 // without local lamps. This supports consistent wall relief and prevents
 // a single enormous quad from spanning a multi-bay Gothic facade.
 // v2.171: the 4m Gothic bay relief must have actual vertices at bay
 // boundaries. Uniform 1m tessellation often skips these boundaries on
 // procedurally split walls, making the new relief nearly invisible.
 // Keep the industrial fast path and a hard limit on extra draw submissions.
 const bool gothicWall= gothicMasonryRoom || mat==6;
 const int columns=(roomLights.empty() && !gothicWall)?1:
   std::clamp(int(std::ceil(length/(gothicWall?.45:1.0))),1,48);
 const double height=std::max(hiA-lowA,hiB-lowB);
 const int rows=roomLights.empty()?1:std::clamp(int(std::ceil(height/1.25)),1,12);
 // v2.165: Gothic walls need enough vertical vertices to express
 // the new base/cornice relief even in rooms without light fixtures.
 // This is a bounded draw-only subdivision; portal edges stay unchanged.
 const int reliefRows=basalt && height>.1?std::clamp(int(std::ceil(height/1.75)),2,12):1;
 const int shadingRows=std::max(rows,reliefRows);
 // v2.131: World-anchored Gothic masonry UVs prevent visible texture
 // restarts at the joins between collinear wall segments. Retain the old
 // local coordinates for industrial/procedural non-Gothic materials.
 // The dominant-axis projection keeps horizontal texture density stable
 // even when a wall is diagonal; the sign follows world coordinates.
 const bool worldMasonryUV=basalt;
 // v2.139: use a canonical world-space wall tangent rather than dominant
 // axis projection. Axis projection compresses masonry on diagonal walls,
 // and reversals can introduce a different course scale. A canonical tangent
 // gives equal texel density on all bearings and stable reversed edges.
 const sector::V wallDelta=b-a;
 const double wallLength=std::sqrt(sector::len2(wallDelta));
 const bool canonicalForward=wallDelta.x>0 || (wallDelta.x==0 && wallDelta.y>=0);
 const double canonicalSign=canonicalForward?1.0:-1.0;
 const sector::V masonryTangent=wallLength>1e-9?
   sector::V{wallDelta.x*canonicalSign/wallLength,wallDelta.y*canonicalSign/wallLength}:
   sector::V{1.0,0.0};
 const auto masonryU=[&](sector::V point,double localU){
  return worldMasonryUV?(point.x*masonryTangent.x+point.y*masonryTangent.y)*.32:localU;
 };
 const double u=length*.32;
 const auto bayPosition=[&](sector::V point){
  const double along=point.x*masonryTangent.x+point.y*masonryTangent.y;
  return along/4.0-std::floor(along/4.0);
 };
 // v2.172: Keep every retained 4m structural bay boundary ahead of
 // optional subdivisions. v2.171 merged both sets and then decimated by
 // array index, which silently discarded precisely the bay edges it added.
 // Reserve the final slot for the endpoint and enforce the 48-cell budget.
 std::vector<double> wallCuts{0.0};
 wallCuts.reserve(49);
 if(gothicWall && length>1e-6){
  const double start=a.x*masonryTangent.x+a.y*masonryTangent.y;
  const double finish=b.x*masonryTangent.x+b.y*masonryTangent.y;
  const double lo=std::min(start,finish),hi=std::max(start,finish);
  if(hi-lo>1e-9){
   const double first=std::floor(lo/4.0)+1.0;
   const double last=std::ceil(hi/4.0)-1.0;
   const double count=std::max(0.0,last-first+1.0);
   // Long procedural walls cannot fit all bays: select a bounded,
   // evenly distributed subset rather than truncating the far end.
   const int kept=std::min(47,int(std::min(count,1000000.0)));
   for(int i=0;i<kept;++i){
    const double ordinal=count<=47.0?double(i):
      std::floor((double(i)+.5)*count/double(kept));
    const double edge=(first+ordinal)*4.0;
    const double t=(edge-start)/(finish-start);
    if(t>1e-6 && t<1.0-1e-6)wallCuts.push_back(t);
   }
  }
 }
 // Fill the unused budget with evenly spaced samples, never removing
 // the structural boundaries already selected.
 // v2.176: distribute the *remaining* tessellation budget over the
 // largest existing spans, preserving all mandatory Gothic bay boundaries.
 // The previous fixed uniform sampling left long unshaded gaps whenever
 // many mandatory bay cuts were already present; its `remaining` variable
 // was never decremented and did not actually govern the distribution.
 const int desiredCells=std::min(48,std::max(columns,int(wallCuts.size())));
 while(int(wallCuts.size())<desiredCells){
  std::sort(wallCuts.begin(),wallCuts.end());
  double largest=-1.0,midpoint=-1.0;
  for(size_t k=0;k<wallCuts.size();++k){
   const double right=(k+1<wallCuts.size())?wallCuts[k+1]:1.0;
   const double gap=right-wallCuts[k];
   if(gap>largest){largest=gap;midpoint=(right+wallCuts[k])*.5;}
  }
  if(largest<=2e-6 || midpoint<=1e-6 || midpoint>=1.0-1e-6)break;
  wallCuts.push_back(midpoint);
 }
 std::sort(wallCuts.begin(),wallCuts.end());
 wallCuts.erase(std::unique(wallCuts.begin(),wallCuts.end(),
  [](double x,double y){return std::abs(x-y)<1e-6;}),wallCuts.end());
 wallCuts.push_back(1.0);
 // v2.174: place actual vertices at the base and cornice relief boundaries.
 // Uniform height samples can miss both transitions on low walls and
 // collapse the intended relief into a nearly constant tint. This changes
 // only visual tessellation, not collision or doorway topology.
 std::vector<double> heightCuts;
 heightCuts.reserve(40);
 for(int iy=0;iy<=shadingRows;++iy)heightCuts.push_back(double(iy)/shadingRows);
 if(basalt && !flatWallProbe){
  // Match every relief break with an actual mesh vertex; otherwise
  // large walls interpolate away the string courses between samples.
  for(double boundary:{.24,.275,.32,.36,.365,.37,.39,.415,.42,.64,.645,.685,.69,.735,.76,.82,.83,.885})
   heightCuts.push_back(boundary);
 }
 std::sort(heightCuts.begin(),heightCuts.end());
 heightCuts.erase(std::unique(heightCuts.begin(),heightCuts.end(),
  [](double x,double y){return std::abs(x-y)<1e-6;}),heightCuts.end());
 // v2.175: Submit the entire tessellated wall as one GL_QUADS batch.
 // Previously every column restarted glBegin/glEnd, multiplying driver
 // calls by up to 32 for each of thousands of cathedral wall surfaces.
 // Geometry, ordering, UVs, lighting and portal apertures are unchanged.
 // WALL_STATIC_MESH_BEGIN
 // Large walls benefit from reusing positions, UVs and relief tint. Tiny
 // quads and a saturated arena use the existing bounded rolling cache.
 const size_t maxVertexCount=4*(wallCuts.size()-1)*(heightCuts.size()-1);
 const bool eligible=!referenceDraw&&maxVertexCount>=128;
 WallMeshKey meshKey;
 const std::vector<WallMeshVertex>* cached=nullptr;
 if(eligible){
  meshKey=wallMeshKey(a,b,lowA,lowB,hiA,hiB,basalt,flatWallProbe,r,g,bl,wallCuts,heightCuts);
  cached=staticWallMeshes.find(meshKey);
 }
 const auto submit=[](const WallMeshVertex& vertex){
  glColor3f(vertex.color[0],vertex.color[1],vertex.color[2]);
  glTexCoord2d(vertex.uv[0],vertex.uv[1]);v({vertex.position[0],-vertex.position[2]},vertex.position[1]);
 };
 if(cached){
  if(!trySubmitWallVbo(meshKey,*cached)){
   if(!trySubmitCachedWallArray(*cached)){
    auditedBegin(GL_QUADS);for(const auto& vertex:*cached)submit(vertex);auditedEnd();
   }
  }
 }else{
 const bool retainMesh=eligible&&staticWallMeshes.canReserve(maxVertexCount);
 std::vector<WallMeshVertex> recorded;if(retainMesh)recorded.reserve(maxVertexCount);
 WallLightingGridCache lighting;
 const auto emitWallVertex=[&](size_t column,size_t row,sector::V p,double z,double bottom,double top,double x){
  const auto color=lighting.sample(column,row,referenceDraw,[&](){
   return wallLightColor(p,z,flatWallProbe?.68f:r,flatWallProbe?.68f:g,flatWallProbe?.68f:bl,
                         basalt,flatWallProbe,bottom,top,bayPosition(p));
  });
  const WallMeshVertex vertex{p,z,masonryU(p,u*x),z*.28,color};
  submit(vertex);if(retainMesh)recorded.push_back(vertex);
 };
 auditedBegin(GL_QUADS);
 for(size_t ix=0;ix+1<wallCuts.size();++ix){
  const double x0=wallCuts[ix],x1=wallCuts[ix+1];
  // Reject degenerate strips before submitting vertices; zero-area quads
  // cause z-fighting and unstable interpolation near split portal edges.
  if(x1-x0<=1e-6)continue;
  const sector::V p0=a+(b-a)*x0,p1=a+(b-a)*x1;
  const double bottom0=lowA+(lowB-lowA)*x0,bottom1=lowA+(lowB-lowA)*x1;
  const double top0=hiA+(hiB-hiA)*x0,top1=hiA+(hiB-hiA)*x1;
  for(size_t iy=0;iy+1<heightCuts.size();++iy){
   const double y0=heightCuts[iy],y1=heightCuts[iy+1];
   if(y1-y0<=1e-6)continue;
   // v2.177: a normalized interval can still have negligible physical
   // height on a clipped/sloping portal edge. Avoid zero-area depth writes.
   if(std::min((top0-bottom0)*(y1-y0),(top1-bottom1)*(y1-y0))<=1e-6)continue;
   const double z00=bottom0+(top0-bottom0)*y0,z01=bottom0+(top0-bottom0)*y1;
   const double z10=bottom1+(top1-bottom1)*y0,z11=bottom1+(top1-bottom1)*y1;
   emitWallVertex(ix,iy,p0,z00,bottom0,top0,x0);
   emitWallVertex(ix+1,iy,p1,z10,bottom1,top1,x1);
   emitWallVertex(ix+1,iy+1,p1,z11,bottom1,top1,x1);
   emitWallVertex(ix,iy+1,p0,z01,bottom0,top0,x0);
  }
 }
 auditedEnd();
 if(retainMesh)staticWallMeshes.retain(std::move(meshKey),std::move(recorded));
 }
 probeWallColor=oldProbeWall;
 // WallTextureState restores GL color, texture binding and enable state.
}
// Architectural details are generated deterministically from the sector layout.
// They are decorative geometry only: portals, collision and gameplay remain unchanged.
// Seeded solid architectural geometry, drawn with real depth and world-aligned UVs.
// Details are intentionally outside portal apertures and do not alter collision.
// Architectural projections must face the room interior, not the exterior.
// Sector generator uses CCW polygon walls (interior on the LEFT); handle
// reversed polygons too so future procedural themes remain safe.
sector::V roomFacingNormal(const sector::Room& room,sector::V edge){
 double signedTwiceArea=0.0;
 for(const auto& w:room.walls) signedTwiceArea+=sector::cross(w.a,w.b);
 const double length=std::sqrt(sector::len2(edge));
 if(length<1e-8)return {0,0};
 const double sign=signedTwiceArea>=0.0?1.0:-1.0;
 return {-edge.y*sign/length,edge.x*sign/length};
}
// v2.36: world-aligned vault elevation at a shared room boundary.
// The same profile used by the visible vault mesh is sampled for seam closure.
double vaultBoundaryElevation(const sector::Room& r,sector::V pt){
 if(!roomHasVaultCanopy(r)&&!roomUsesAdaptiveVault(r))return r.ceil;
 double minX=1e9,maxX=-1e9,minY=1e9,maxY=-1e9;
 for(const auto& edge:r.walls){
  minX=std::min(minX,edge.a.x);maxX=std::max(maxX,edge.a.x);
  minY=std::min(minY,edge.a.y);maxY=std::max(maxY,edge.a.y);
 }
 if(maxX-minX<1e-6||maxY-minY<1e-6)return r.ceil;
 const double u=2.*(pt.x-minX)/(maxX-minX)-1.;
 const double vv=2.*(pt.y-minY)/(maxY-minY)-1.;
 return std::clamp(cathedral::profile(r.ceil,r.floor).elevation(u,vv),r.floor,r.ceil);
}
// v2.59.97: A closed portal may have neighbor==-1. Every decorative pass,
// including high clerestory and lancet geometry, must consult the same door
// ownership data as the actual door renderer. Otherwise the late passes
// place large opaque quads over otherwise valid animated door openings.
static bool isDoorWall(size_t room,size_t wall,const std::vector<sector::Door>& doors){
 return std::any_of(doors.begin(),doors.end(),[&](const sector::Door& d){
  return (d.room==static_cast<int>(room)&&d.wall==static_cast<int>(wall)) ||
         (d.otherRoom==static_cast<int>(room)&&d.otherWall==static_cast<int>(wall));
 });
}
static bool isGothicMasonryKind(int kind);
extern bool gothicMasonryRoom;
void architecture(const sector::World& world,const sector::Room& r,size_t index,const Art& art,double distanceSquared,uint32_t seed,const std::vector<sector::Door>& doors){
 // Architectural ornaments use textured masonry, untextured ribs and trim.
 // Keep their GL state local so no roof/portal decoration can contaminate
 // the following room's materials, even when an early cull returns.
 struct ArchitectureStateScope {
  GLboolean textureEnabled=GL_FALSE;
  GLint textureBinding=0;
  GLfloat color[4]={1.f,1.f,1.f,1.f};
  GLfloat lineWidth=1.f;
  ArchitectureStateScope(){
   textureEnabled=glIsEnabled(GL_TEXTURE_2D);
   glGetIntegerv(GL_TEXTURE_BINDING_2D,&textureBinding);
   glGetFloatv(GL_CURRENT_COLOR,color);
   glGetFloatv(GL_LINE_WIDTH,&lineWidth);
  }
  ~ArchitectureStateScope(){
   glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(textureBinding));
   if(textureEnabled)glEnable(GL_TEXTURE_2D);else glDisable(GL_TEXTURE_2D);
   glColor4fv(color);
   glLineWidth(lineWidth);
  }
 } architectureStateScope;
 ArchitectureTraceScope traceScope(static_cast<int>(index));
 struct GothicMasonryScope {
  bool previous;
  GothicMasonryScope():previous(gothicMasonryRoom){}
  ~GothicMasonryScope(){gothicMasonryRoom=previous;}
 } gothicMasonryScope;
 gothicMasonryRoom=cathedralViewWallContinuity || cathedral::thresholdMasonry(world,doors,index);
 WallAuditScope auditScope(static_cast<int>(index),-1,-1,"architectural_decoration");
 // v2.59.97: Vault ceilings are the ONLY ceiling for these rooms. Never
 // distance-cull the entire architecture pass: that previously removed the
 // roof as the player moved away while surface() intentionally skipped its
 // planar counterpart, exposing the sky through cathedral chambers.
 if(r.walls.size()<3)return;
 if(distanceSquared>70.*70. && !roomHasVaultCanopy(r) && !roomUsesAdaptiveVault(r))return;
 uint32_t theme=procedural_art::mix(seed^uint32_t(index*2654435761u)^uint32_t(r.kind*2246822519u));
 const float c=.60f+float((theme>>12)%25)/100.f;
 // v2.70: architectural ornament must not inherit generated factory wall atlases.
 // wallQuad already owns Gothic masonry, but directly submitted pilaster and
 // cornice primitives inherit this initial binding until explicitly changed.
 // Roof rendering disables GL_TEXTURE_2D; binding an atlas alone does NOT
 // re-enable texturing. Restore it before the first decorative primitive.
 glEnable(GL_TEXTURE_2D);
 glBindTexture(GL_TEXTURE_2D,gothicMasonryRoom?art.basalt:((theme&1)?art.wallAlt:art.wall));
 const char* detailLod=std::getenv("RETRO_FPS_DETAIL_LOD");
 const bool detailLodEnabled=detailLod && std::strcmp(detailLod,"1")==0;
 // Room distance is invariant across all its walls.
 // Conservative lower bound: a large room may have nearby walls even when its center is far away.
 const char* vaultLod=std::getenv("RETRO_FPS_VAULT_LOD");
 const bool vaultLodEnabled=vaultLod && std::strcmp(vaultLod,"1")==0;
 double nearestRoomDistance=0.;
 if(detailLodEnabled || vaultLodEnabled){
  double radiusSquared=0.;
  for(const auto& wall:r.walls){
   radiusSquared=std::max({radiusSquared,sector::len2(wall.a-r.center),sector::len2(wall.b-r.center)});
  }
  nearestRoomDistance=std::max(0.,std::sqrt(distanceSquared)-std::sqrt(radiusSquared));
 }
 const bool distantDetail=detailLodEnabled && nearestRoomDistance>40.;
 const bool mediumDetail=detailLodEnabled && nearestRoomDistance>25.;
 // Massive layered pilasters: recessed shaft, pedestal, capital and upper cornice.
 for(size_t j=0;j<r.walls.size();++j){const auto& wall=r.walls[j];
  WallAuditScope wallOwner(static_cast<int>(index),static_cast<int>(j),wall.neighbor,"architectural_decoration");
  // Door-aware ornament culling: some closed doors have neighbor == -1.
  // Never span their opening with solid-wall cathedral relief.
  const bool doorway=isDoorWall(index,j,doors);
  if(wall.neighbor>=0 || doorway)continue;
  const sector::V d=wall.b-wall.a;double len=std::sqrt(sector::len2(d));if(len<2.7)continue;
  const sector::V normal=roomFacingNormal(r,d);
  // Opt-in experiment: reduce decorative pilasters only; retain roofs and walls.
  const int count=std::min(4,std::max(1,int(len/4.0)));
  for(int k=1;k<=count;++k){
   // Keep the surviving pilaster at its original position across LOD transitions.
   // Medium distance keeps alternating original positions; far keeps one.
   if(distantDetail && k!=(count+1)/2)continue;
   if(mediumDetail && !distantDetail && k%2!=((count+1)/2)%2)continue;
   double t=double(k)/(count+1);sector::V center=wall.a+d*t;
   double base=r.floorAt(center),height=r.ceil-base;if(height<2.4)continue;
   const double width=.15+double((theme>>(k%16))&3)*.025;
   for(int tier=0;tier<3;++tier){double bottom=tier==0?base+.02:tier==1?base+.34:r.ceil-.38;
    double top=tier==0?base+.34:tier==1?r.ceil-.38:r.ceil-.07;
    double half=tier==1?width:width*1.5;double protrude=tier==1?.13:.22;
    sector::V a=center-d*(half/len),b=center+d*(half/len),a2=a+normal*protrude,b2=b+normal*protrude;
    // v2.63: Gothic pilasters read as masonry rather than cool metallic
    // strips. Other procedural themes retain their original palette.
    const bool gothicStone=isGothicMasonryKind(r.kind);
    glColor3f(gothicStone?c*.71f:c*(tier==1?.70f:.95f),
              gothicStone?c*.69f:c*.78f,
              gothicStone?c*.65f:c*.91f);
    wallQuad(a2,b2,bottom,bottom,top,top,1,art);
    wallQuad(a,a2,bottom,bottom,top,top,1,art);
    wallQuad(b2,b,bottom,bottom,top,top,1,art);
   }
  }
  // Contrasting low wall plinth establishes a readable material boundary.
  if(r.ceil-r.floor>2.5){
   glColor3f(isGothicMasonryKind(r.kind)?c*.70f:c*.62f,
             isGothicMasonryKind(r.kind)?c*.68f:c*.73f,
             isGothicMasonryKind(r.kind)?c*.64f:c*.82f);
   wallQuad(wall.a+normal*.07,wall.b+normal*.07,r.floor+.06,r.floor+.06,r.floor+.22,r.floor+.22,1,art);
  }
 // Continuous lintel with a bright inlaid band on solid walls only.
  if(r.ceil-r.floor>2.5){glColor3f(c,c*.87f,c*.70f);
   wallQuad(wall.a+normal*.055,wall.b+normal*.055,r.ceil-.38,r.ceil-.38,r.ceil-.25,r.ceil-.25,1,art);
  }
 }
 // v2.59.224: cathedral floor-to-wall transition, with a continuous
 // stone skirting, inset dark relief and brass course. Each band belongs to
 // one SOLID wall only; door and portal apertures remain entirely clear.
 // These decorative faces do not change walkable geometry or collisions.
 if(!r.outdoor && isGothicMasonryKind(r.kind)){
  glDisable(GL_TEXTURE_2D);
  for(size_t wi=0;wi<r.walls.size();++wi){
   const auto& wall=r.walls[wi];
   WallAuditScope owner(static_cast<int>(index),static_cast<int>(wi),wall.neighbor,"cathedral_floor_skirting_221");
   if(wall.neighbor>=0 || isDoorWall(index,wi,doors))continue;
   const sector::V edge=wall.b-wall.a;
   const double length=std::sqrt(sector::len2(edge));
   if(length<3.0)continue;
   const sector::V inward=roomFacingNormal(r,edge);
   const sector::V a=wall.a+edge*(.12/length)+inward*.16;
   const sector::V b=wall.b-edge*(.12/length)+inward*.16;
   const double za=r.floorAt(a),zb=r.floorAt(b);
   // Keep all four courses in wall order under the same texture state.
   OrderedArchitectureBatch skirtingBatch;
   const auto course=[&](double lo,double hi,float rr,float gg,float bb){
    glColor3f(rr,gg,bb);skirtingBatch.begin(GL_QUADS);
    v(a,za+lo);v(b,zb+lo);v(b,zb+hi);v(a,za+hi);
   };
   course(.07,.24,.17f,.19f,.22f);
   course(.24,.35,.63f,.49f,.29f);
   course(.35,.58,.33f,.35f,.38f);
   course(.58,.64,.79f,.61f,.33f);
  }
  glEnable(GL_TEXTURE_2D);
 }
 // v2.59.333: The legacy monumental-bay pass is the source of the
 // full-height cyan/orange light bars and gold crossbars still visible in
 // v2.59.332. Cathedral kinds 72/73 already own dedicated Gothic lancets.
 // Keep this older decorative system for non-cathedral room themes only.
 // v0.65: Monumental, readable architectural bays on solid walls.
 // All decorative geometry is visual only; door apertures and collision are untouched.
 // Draw after ordinary trim so the high-contrast forms dominate the silhouette.
 bool bordersCathedral=cathedral::thresholdMasonry(world,doors,index);
 for(const auto& edge:r.walls){
  if(edge.neighbor>=0 && size_t(edge.neighbor)<world.rooms.size() &&
     isGothicMasonryKind(world.rooms[size_t(edge.neighbor)].kind)){
   bordersCathedral=true;break;
  }
 }
 // Transitional rooms share the cathedral's sight lines. Industrial light
 // bars in those rooms previously appeared through Gothic portals.
 if(!isGothicMasonryKind(r.kind) && !bordersCathedral){
 glDisable(GL_TEXTURE_2D);
 for(size_t j=0;j<r.walls.size();++j){const auto& wall=r.walls[j];
  WallAuditScope wallOwner(static_cast<int>(index),static_cast<int>(j),wall.neighbor,"architectural_decoration");
  // Door-aware ornament culling: some closed doors have neighbor == -1.
  // Never span their opening with solid-wall cathedral relief.
  const bool doorway=isDoorWall(index,j,doors);
  if(wall.neighbor>=0 || doorway)continue;
  sector::V delta=wall.b-wall.a;double length=std::sqrt(sector::len2(delta));
  if(length<3.8)continue;
  sector::V along=delta*(1./length),toward=roomFacingNormal(r,delta);
  sector::V mid=(wall.a+wall.b)*.5;
  const double floor=r.floorAt(mid),height=r.ceil-floor;
  if(height<3.5)continue;
  const int bays=cathedral::bays(length).count;
  OrderedArchitectureBatch bayBatch;
  for(int bay=0;bay<bays;++bay){
   const double fraction=(bay+.5)/bays;
   const sector::V center=wall.a+delta*fraction;
   const double half=std::min(1.05,length/(bays*3.0));
   const double base=r.floorAt(center),top=r.ceil-.18;
   // Massive symmetrical shafts, capitals and a suspended central keystone.
   for(int side=-1;side<=1;side+=2){
    sector::V foot=center+along*(side*half);
    sector::V left=foot-along*.19+toward*.12;
    sector::V right=foot+along*.19+toward*.12;
    glColor3f(.12f,.18f,.25f);
    bayBatch.begin(GL_QUADS);v(left,base+.12);v(right,base+.12);v(right,top);v(left,top);
    glColor3f(.37f,.42f,.49f);
    bayBatch.begin(GL_QUADS);v(left-along*.08,base+.12);v(right+along*.08,base+.12);v(right+along*.08,base+.50);v(left-along*.08,base+.50);
    glColor3f(.48f,.40f,.28f);
    bayBatch.begin(GL_QUADS);v(left-along*.10,top-.43);v(right+along*.10,top-.43);v(right+along*.10,top);v(left-along*.10,top);
   }
   // Tall illuminated inset makes the architecture distinguishable at a distance.
   const bool cyan=((theme>>((bay+j)%16))&1u)!=0;
   glColor3f(cyan?.07f:.88f,cyan?.72f:.28f,cyan?.96f:.045f);
   sector::V a=center-along*.075+toward*.16;
   sector::V b=center+along*.075+toward*.16;
   bayBatch.begin(GL_QUADS);v(a,base+1.0);v(b,base+1.0);v(b,top-.55);v(a,top-.55);
   // Horizontal crown unifies the bay as one monumental wall composition.
   glColor3f(.30f,.35f,.43f);
   a=center-along*(half+.31)+toward*.15;
   b=center+along*(half+.31)+toward*.15;
   bayBatch.begin(GL_QUADS);v(a,top-.43);v(b,top-.43);v(b,top-.19);v(a,top-.19);
  }
 }
 } // End legacy monumental bays; never draw them in Gothic cathedral rooms.
 // v2.59.331: wall-owned Gothic lancet bays. Remove the former monumental
 // freestanding-looking facade: projecting bronze pilasters, three-layer
 // parapets, full-width crossbars and duplicated clerestory faces obscured
 // the actual vault junction. Draw restrained stone-bound insets on SOLID
 // walls only; never alter portals, collision or ceiling mesh ownership.
 if(!r.outdoor && (r.kind==72 || r.kind==73) && r.ceil-r.floor>=8.0){
  glDisable(GL_TEXTURE_2D);
  const auto lancetCull=glIsEnabled(GL_CULL_FACE);
  if(lancetCull)glDisable(GL_CULL_FACE);
  for(size_t wi=0;wi<r.walls.size();++wi){
   const auto& wall=r.walls[wi];
   WallAuditScope owner(static_cast<int>(index),static_cast<int>(wi),wall.neighbor,"gothic_lancet_331");
   if(wall.neighbor>=0 || isDoorWall(index,wi,doors))continue;
   const sector::V edge=wall.b-wall.a;
   const double length=std::sqrt(sector::len2(edge));
   if(!std::isfinite(length)||length<4.5)continue;
   const sector::V along=edge*(1.0/length),inward=roomFacingNormal(r,edge);
   const int bays=std::clamp(int(length/5.0),1,4);
   OrderedArchitectureBatch bayBatch;
   for(int bi=0;bi<bays;++bi){
    const sector::V center=wall.a+edge*((bi+.5)/bays);
    const double half=std::min(.89,length/(bays*5.0));
    const double floor=std::max(r.floorAt(center-along*(half+.26)),r.floorAt(center+along*(half+.26)));
    const double height=r.ceil-floor;
    if(!std::isfinite(height)||height<5.)continue;
    const double low=floor+1.23,shoulder=floor+std::min(5.15,height*.61);
    const double apex=shoulder+std::min(1.48,height*.22);
    const auto pt=[&](double x,double depth){return center+along*x+inward*depth;};
    const auto rect=[&](double x0,double x1,double bottom,double top,double depth){
     v(pt(x0,depth),bottom);v(pt(x1,depth),bottom);
     v(pt(x1,depth),top);v(pt(x0,depth),top);
    };
    bayBatch.begin(GL_QUADS);
    glColor3f(.047f,.057f,.084f);
    rect(-half-.14,half+.14,low,shoulder,.045);
    for(int row=0;row<5;++row){
     cathedralGlassColor(bi,row);
     rect(-half,half,low+(shoulder-low)*row/5.+.018,
          low+(shoulder-low)*(row+1)/5.-.018,.072);
    }
    glColor3f(.265f,.30f,.37f);
    rect(-.043,.043,low,shoulder,.105);
    for(int side : {-1,1}){
     const double x=side*half;
     const auto reveal=cathedral::lancetReveal(half);
     const double front=side*reveal.faceWidth,back=side*reveal.outerWidth;
     // Sloping outer masonry runs from the wall shadow to the proud face.
     glColor3f(.115f,.135f,.18f);
     v(pt(back,reveal.backDepth),low);v(pt(front,reveal.faceDepth),low);
     v(pt(front,reveal.faceDepth),shoulder);v(pt(back,reveal.backDepth),shoulder);
     // Deep jamb returns and separate courses over the dark mortar bed.
     glColor3f(.105f,.125f,.17f);
     v(pt(x,.06),low);v(pt(x,reveal.faceDepth),low);
     v(pt(x,reveal.faceDepth),shoulder);v(pt(x,.06),shoulder);
     for(int k=0;k<8;++k){
      const float tone=(k%2)?.44f:.37f;
      glColor3f(tone,tone+.023f,tone+.05f);
      rect(std::min(x,front),std::max(x,front),
           low+(shoulder-low)*k/8.,low+(shoulder-low)*(k+1)/8.-.012,reveal.faceDepth);
     }
     // Matching inner and outer arcs meet at a common vertical joint.
     const auto arcX=[&](double t,double width){return side*reveal.x(width,t);};
     for(int k=0;k<6;++k){
      const double t=k/6.,u=(k+1)/6.;
      const double za=shoulder+(apex-shoulder)*t,zb=shoulder+(apex-shoulder)*u;
      const double xa=arcX(t,half),xb=arcX(u,half);
      cathedralGlassColor(bi,4);
      if(k==5)bayBatch.begin(GL_TRIANGLES);
      v(pt(0,.072),za);v(pt(xa,.072),za);v(pt(xb,.072),zb);
      if(k!=5)v(pt(0,.072),zb);
      bayBatch.begin(GL_QUADS);
      glColor3f(.19f,.205f,.255f);
      v(pt(xa,.072),za);v(pt(xb,.072),zb);v(pt(xb,reveal.faceDepth),zb);v(pt(xa,reveal.faceDepth),za);
      const float tone=k==5?.61f:(k%2?.46f:.39f);
      glColor3f(tone,tone+.015f,tone+.034f);
      v(pt(xa,reveal.faceDepth),za);v(pt(arcX(t,reveal.faceWidth),reveal.faceDepth),za+reveal.faceRise*t);
      v(pt(arcX(u,reveal.faceWidth),reveal.faceDepth),zb+reveal.faceRise*u);v(pt(xb,reveal.faceDepth),zb);
      const float shade=.12f+.085f*float(t);
      glColor3f(shade,shade+.018f,shade+.05f);
      v(pt(arcX(t,reveal.faceWidth),reveal.faceDepth),za+reveal.faceRise*t);
      v(pt(arcX(t,reveal.outerWidth),reveal.backDepth),za+reveal.outerRise*t);
      v(pt(arcX(u,reveal.outerWidth),reveal.backDepth),zb+reveal.outerRise*u);
      v(pt(arcX(u,reveal.faceWidth),reveal.faceDepth),zb+reveal.faceRise*u);
     }
    }
    glColor3f(.42f,.44f,.50f);
    rect(-half-.24,half+.24,low-.15,low,.245);
    glColor3f(.61f,.63f,.67f);
    v(pt(-half-.24,.02),low);v(pt(half+.24,.02),low);
    v(pt(half+.24,.245),low);v(pt(-half-.24,.245),low);
   }
  }
  if(lancetCull)glEnable(GL_CULL_FACE);
 }
 glEnable(GL_TEXTURE_2D);
 // v0.73: monumental cathedral pointed arches and localized wall illumination.
 // Generated only on solid walls: portals and moving doors remain untouched.
 // v2.59.220: tall nave walls have a single facade owner. The newer
 // monumental scheme already owns the window, arch and pier volumes;
 // stacking the legacy arcade over it caused z-fighting and intersecting
 // lancets, capitals and cornices. Keep legacy arcade in shorter rooms.
 if(!r.outdoor && (r.kind==72 || r.kind==73) &&
    r.ceil-r.floor>=6.0 && r.ceil-r.floor<8.0){
  glDisable(GL_TEXTURE_2D);
  for(size_t wi=0;wi<r.walls.size();++wi){
   const auto& wall=r.walls[wi];
   WallAuditScope wallOwner(static_cast<int>(index),static_cast<int>(wi),wall.neighbor,"cathedral_architecture");
   OrderedArchitectureBatch wallBatch;
   if(wall.neighbor>=0 || isDoorWall(index,wi,doors))continue;
   sector::V edge=wall.b-wall.a;
   const double length=std::sqrt(sector::len2(edge));
   if(length<4.8)continue;
   const sector::V along=edge*(1./length), inward=roomFacingNormal(r,edge);
   const auto bayLayout=cathedral::bays(length);
   const int bayCount=bayLayout.count;
   for(int bi=0;bi<bayCount;++bi){
    sector::V center=wall.a+edge*bayLayout.center(bi);
    const double base=r.floorAt(center), roomHeight=r.ceil-base;
    const double half=std::min(1.75,length/(bayCount*2.7));
    const double vaultSpring=cathedral::profile(r.ceil,base).spring;
    const double shoulder=std::max(base+1.25,std::min(base+roomHeight*.60,cathedral::archShoulder(cathedral::profile(r.ceil,base))));
    const double apex=std::max(shoulder+.65,cathedral::archApex(cathedral::profile(r.ceil,base)));
    // v1.00.0: high clerestory gallery — layered, non-traversable stone
    // architecture above the main arcade. All stations share the bay layout.
    // Remains below the vault springline; no portal or collision modification.
    if(roomHeight>=7.0 && shoulder>base+3.6){
     // Place the clerestory strictly ABOVE the arcade crown, rather than
     // allowing the two tiers to overlap (the v1.00 layout did).
     const double galleryBottom=apex+.18;
     const double galleryTop=vaultSpring-.16;
     const double galleryHalf=std::min(half*.83,1.18);
     const sector::V facade=center+inward*.36;
     if(galleryTop>galleryBottom+.48){
      // Deep shadowed inset creates a second vertical architectural tier.
      glColor3f(.075f,.095f,.13f);
      wallBatch.begin(GL_QUADS);
      v(facade-along*galleryHalf,galleryBottom);
      v(facade+along*galleryHalf,galleryBottom);
      v(facade+along*galleryHalf,galleryTop);
      v(facade-along*galleryHalf,galleryTop);
      // v2.281: gallery shadow is a blind, backed stone recess, not an
      // unexplained dark hole high above the arcade. Horizontal courses
      // and alternating joints make the wall legible even at a distance.
      glColor3f(.24f,.27f,.30f);
      for(int course=1;course<6;++course){
       const double z=galleryBottom+(galleryTop-galleryBottom)*course/6.;
       const sector::V face=facade+inward*.008;
       wallBatch.begin(GL_QUADS);
       v(face-along*galleryHalf,z-.014);v(face+along*galleryHalf,z-.014);
       v(face+along*galleryHalf,z+.014);v(face-along*galleryHalf,z+.014);

      }
      // Projecting sill and cornice with visible top/underside returns.
      for(int tier=0;tier<2;++tier){
       const double z=tier?galleryTop:galleryBottom;
       const sector::V back=center+inward*.33,front=center+inward*.60;
       const double width=galleryHalf+.13;
       glColor3f(tier?.32f:.27f,tier?.35f:.30f,tier?.40f:.36f);
       wallBatch.begin(GL_QUADS);
       v(back-along*width,z);v(back+along*width,z);
       v(front+along*width,z);v(front-along*width,z);
       glColor3f(.16f,.19f,.24f);
       v(front-along*width,z-.12);v(front+along*width,z-.12);
       v(front+along*width,z);v(front-along*width,z);

      }
      // v1.03.0: three individually recessed, pointed clerestory lights.
      // Their dark backing sits behind the masonry tracery; the pointed
      // heads are built from two triangular facets rather than flat rectangles.
      // These are solid-wall ornaments only, never openings in collision walls.
      const double lightBottom=galleryBottom+.18;
      const double lightShoulder=galleryTop-.27;
      const double lightApex=galleryTop-.075;
      const double lightHalf=galleryHalf*.205;
      if(lightShoulder>lightBottom+.18 && lightHalf>.07){
       for(int light=-1;light<=1;++light){
        const sector::V axis=facade+along*(light*galleryHalf*.59);
        const sector::V rear=axis-inward*.045;
        const sector::V face=axis+inward*.065;
        const float glow=(light==0)?.12f:.07f;
        glColor3f(.018f,.035f+glow*.15f,.058f+glow);
        wallBatch.begin(GL_QUADS);
        v(rear-along*lightHalf,lightBottom);v(rear+along*lightHalf,lightBottom);
        v(rear+along*lightHalf,lightShoulder);v(rear-along*lightHalf,lightShoulder);

        wallBatch.begin(GL_TRIANGLES);
        v(rear-along*lightHalf,lightShoulder);
        v(rear+along*lightHalf,lightShoulder);
        v(rear,lightApex);

        // Two full-depth jambs and a pointed stone head frame the recess.
        glColor3f(.36f,.39f,.43f);
        const double rim=std::min(.065,lightHalf*.26);
        for(int side=-1;side<=1;side+=2){
         const sector::V outer=face+along*(side*(lightHalf+rim));
         const sector::V inner=face+along*(side*lightHalf);
         wallBatch.begin(GL_QUADS);
         v(outer,lightBottom);v(inner,lightBottom);
         v(inner,lightShoulder);v(outer,lightShoulder);
         wallBatch.begin(GL_TRIANGLES);
         v(outer,lightShoulder);v(inner,lightShoulder);
         v(face,lightApex+rim);
        }
        glColor3f(.25f,.29f,.34f);
        wallBatch.begin(GL_QUADS);
        v(face-along*(lightHalf+rim),lightBottom-.045);
        v(face+along*(lightHalf+rim),lightBottom-.045);
        v(face+along*(lightHalf+rim),lightBottom+.035);
        v(face-along*(lightHalf+rim),lightBottom+.035);

       }
      }
      // Three slender vertical mullions, with a restrained stone lintel.
      glColor3f(.34f,.38f,.42f);
      for(int m=-1;m<=1;++m){
       const sector::V post=facade+along*(m*galleryHalf*.72)+inward*.035;
       const double w=.055;
       wallBatch.begin(GL_QUADS);
       v(post-along*w,galleryBottom+.10);v(post+along*w,galleryBottom+.10);
       v(post+along*w,galleryTop-.10);v(post-along*w,galleryTop-.10);

      }
     }
    }
    // A pair of heavy shafts and two sloped segments form a true pointed arch silhouette.
    auto segment=[&](sector::V a,double az,sector::V b,double bz,double thickness){
     sector::V shift=inward*thickness;
     wallBatch.begin(GL_QUADS);v(a,az);v(b,bz);v(b+shift,bz);v(a+shift,az);
    };
    glColor3f(.12f,.17f,.23f);
    for(int side=-1;side<=1;side+=2){
     sector::V foot=center+along*(side*half)+inward*.23;
     sector::V left=foot-along*.25,right=foot+along*.25;
     // Return the engaged shaft into its owning wall and sample each foot
     // on the sloped floor. A front quad alone leaves a floating column.
     const sector::V backLeft=left-inward*(.23+cathedral::solidSeamOverlap);
     const sector::V backRight=right-inward*(.23+cathedral::solidSeamOverlap);
     const double floorLeft=r.floorAt(left)-cathedral::solidSeamOverlap;
     const double floorRight=r.floorAt(right)-cathedral::solidSeamOverlap;
     wallBatch.begin(GL_QUADS);
     v(left,floorLeft);v(right,floorRight);v(right,shoulder);v(left,shoulder);
     v(backLeft,floorLeft);v(left,floorLeft);v(left,shoulder);v(backLeft,shoulder);
     v(right,floorRight);v(backRight,floorRight);v(backRight,shoulder);v(right,shoulder);
     v(backLeft,shoulder);v(left,shoulder);v(right,shoulder);v(backRight,shoulder);

     glColor3f(.45f,.47f,.53f);
     segment(foot,shoulder,center+inward*.23,apex,.22);
     glColor3f(.12f,.17f,.23f);
    }
    // v1.08: raised stone voussoir bands make the pointed arcade legible
    // from the center of the nave. Each block has a distinct front face,
    // underside and projecting return; no wall/portal collision is changed.
    for(int side=-1;side<=1;side+=2){
     for(int stone=0;stone<7;++stone){
      const auto block=cathedral::archStone(half,shoulder,apex,side,stone);
      const sector::V p0=center+along*block.x0+inward*.56;
      const sector::V p1=center+along*block.x1+inward*.56;
      // The rear of each voussoir must enter the wall, not stop .36
      // units in front of it. The front overlaps the shaft springing.
      const sector::V q0=p0-inward*(.56+cathedral::solidSeamOverlap);
      const sector::V q1=p1-inward*(.56+cathedral::solidSeamOverlap);
      const double thick=.19;
      const float shade=(stone%2==0)? .43f:.35f;
      // v1.09: use the same bounded room-local luminaire falloff as
      // cathedral walls and vaults. Per-corner modulation gives each
      // projecting voussoir an illuminated face and darker returns.
      wallBatch.begin(GL_QUADS);
      litWallVertex(p0,block.z0-thick,shade,shade*.95f,shade*.90f);v(p0,block.z0-thick);
      litWallVertex(p1,block.z1-thick,shade,shade*.95f,shade*.90f);v(p1,block.z1-thick);
      litWallVertex(p1,block.z1+thick,shade,shade*.95f,shade*.90f);v(p1,block.z1+thick);
      litWallVertex(p0,block.z0+thick,shade,shade*.95f,shade*.90f);v(p0,block.z0+thick);
      litWallVertex(q0,block.z0-thick,.18f,.21f,.25f);v(q0,block.z0-thick);
      litWallVertex(q1,block.z1-thick,.18f,.21f,.25f);v(q1,block.z1-thick);
      litWallVertex(p1,block.z1-thick,.18f,.21f,.25f);v(p1,block.z1-thick);
      litWallVertex(p0,block.z0-thick,.18f,.21f,.25f);v(p0,block.z0-thick);
      litWallVertex(q0,block.z0+thick,.30f,.32f,.35f);v(q0,block.z0+thick);
      litWallVertex(q1,block.z1+thick,.30f,.32f,.35f);v(q1,block.z1+thick);
      litWallVertex(p1,block.z1+thick,.30f,.32f,.35f);v(p1,block.z1+thick);
      litWallVertex(p0,block.z0+thick,.30f,.32f,.35f);v(p0,block.z0+thick);

     }
    }
    // v2.110: Raised keystone and nested Gothic quatrefoil on each backed
    // pointed arcade. Both are shallow wall-facing relief, not cut-outs.
    // The decoration follows the same center/apex as the existing voussoirs.
    if(half>.65 && apex>shoulder+.65 && std::isfinite(apex)){
     const sector::V boss=center+inward*.585;
     const double z=apex-.27;
     const double radius=std::min(.19,half*.15);
     // A dark recessed diamond behind the raised, light-catching boss.
     glColor3f(.115f,.15f,.19f);
     wallBatch.begin(GL_QUADS);
     v(boss-along*(radius*1.28),z);
     v(boss,z-radius*1.55);
     v(boss+along*(radius*1.28),z);
     v(boss,z+radius*1.55);

     const sector::V relief=boss+inward*.022;
     glColor3f(.48f,.49f,.50f);
     wallBatch.begin(GL_QUADS);
     v(relief-along*radius,z);
     v(relief,z-radius*1.17);
     v(relief+along*radius,z);
     v(relief,z+radius*1.17);

     // Four carved lobes, inset in the keystone; a restrained dark
     // quatrefoil that remains legible from the cathedral nave.
     const sector::V carving=relief+inward*.004;
     glColor3f(.20f,.235f,.27f);
     const double lobe=radius*.31;
     for(int l=0;l<4;++l){
      const double dx=(l==0?-.42:(l==1?.42:0.))*radius;
      const double dz=(l==2?-.42:(l==3?.42:0.))*radius;
      const sector::V c=carving+along*dx;
      wallBatch.begin(GL_QUADS);
      v(c-along*lobe,z+dz);
      v(c,z+dz-lobe);
      v(c+along*lobe,z+dz);
      v(c,z+dz+lobe);

     }
    }
    // v2.111: A pair of concentric, faceted stone archivolt medallion bands
    // surrounds the restored keystone. Shallow, backed relief only: these
    // ornaments never enter the portal/collision geometry.
    if(half>.85 && apex>shoulder+.85 && std::isfinite(apex)){
     const sector::V medallion=center+inward*.613;
     const double cz=apex-.27;
     const double outer=std::min(.275,half*.20);
     constexpr int facets=12;
     for(int ring=0;ring<2;++ring){
      const double rOuter=outer*(ring==0?1.0:.70);
      const double rInner=outer*(ring==0?.84:.58);
      const float shade=ring==0?.38f:.57f;
      glColor3f(shade,shade*.99f,shade*.97f);
      wallBatch.begin(GL_QUADS);
      for(int j=0;j<facets;++j){
       const double a=(6.283185307179586*j)/facets;
       const double b=(6.283185307179586*(j+1))/facets;
       v(medallion+along*(std::cos(a)*rOuter),cz+std::sin(a)*rOuter);
       v(medallion+along*(std::cos(b)*rOuter),cz+std::sin(b)*rOuter);
       v(medallion+along*(std::cos(b)*rInner),cz+std::sin(b)*rInner);
       v(medallion+along*(std::cos(a)*rInner),cz+std::sin(a)*rInner);
      }

     }
    }
    // v0.97: paired three-dimensional pilasters frame each generated wall bay.
    // The pilaster axis and crown share the pointed arch bay dimensions;
    // solid walls only, leaving portals and door collision unchanged.
    const double pilasterTop=shoulder;
    for(int side=-1;side<=1;side+=2){
     const sector::V axis=center+along*(side*half);
     const sector::V front=axis+inward*.53;
     const sector::V back=axis+inward*.13;
     const double shaftHalf=.16;
     const sector::V l=front-along*shaftHalf,rr=front+along*shaftHalf;
     // v2.22: lower-saturation stone shaft foundation.
     glColor3f(.275f,.305f,.345f);
     wallBatch.begin(GL_QUADS);
     v(l,base+.12);v(rr,base+.12);v(rr,pilasterTop);v(l,pilasterTop);

     // v2.21: single material owner for pier front face. Larger stone courses
     // are visible at gameplay distance; no overlaid competing seam systems.
     const double shaftLow=base+.12,shaftHigh=pilasterTop;
     const int courseCount=7;
     for(int course=0;course<courseCount;++course){
      const double low=shaftLow+(shaftHigh-shaftLow)*course/courseCount+.014;
      const double high=shaftLow+(shaftHigh-shaftLow)*(course+1)/courseCount-.018;
      // Subtle mineral tone differences avoid flat, uniform grey.
      const float tone=.245f+.032f*float((course+bi+int(wi))%3);
      glColor3f(tone,tone+.04f,tone+.075f);
      wallBatch.begin(GL_QUADS);
      v(l+inward*.014,low);v(rr+inward*.014,low);
      v(rr+inward*.014,high);v(l+inward*.014,high);

      // Staggered masonry seam divides the broad stone course.
      const sector::V seam=front+along*((course%2==0)?-.045:.055)+inward*.020;
      glColor3f(.13f,.17f,.21f);
      wallBatch.begin(GL_QUADS);
      v(seam-along*.008,low);v(seam+along*.008,low);
      v(seam+along*.008,high);v(seam-along*.008,high);

     }
     // v2.112: three raised, light-catching flutes restore the monumental
     // vertical rhythm of the original engaged cathedral piers. Their small
     // projection is bounded by the existing pier footprint, and they never
     // alter collision or doorway geometry.
     if(shaftHigh>shaftLow+.65){
      const double fluteBottom=shaftLow+.19;
      const double fluteTop=shaftHigh-.30;
      if(fluteTop>fluteBottom+.15){
       for(int flute=-1;flute<=1;++flute){
        const sector::V stripe=front+along*(flute*.085)+inward*.026;
        const double width=.018;
        glColor3f(.39f,.415f,.44f);
        wallBatch.begin(GL_QUADS);
        v(stripe-along*width,fluteBottom);
        v(stripe+along*width,fluteBottom);
        v(stripe+along*width,fluteTop);
        v(stripe-along*width,fluteTop);

        glColor3f(.17f,.20f,.23f);
        wallBatch.begin(GL_QUADS);
        v(stripe+along*width,fluteBottom);
        v(stripe+along*(width+.010),fluteBottom);
        v(stripe+along*(width+.010),fluteTop);
        v(stripe+along*width,fluteTop);

       }
      }
     }
     // v2.113: paired structural collars bind the shaft's flutes and
     // masonry courses into one readable Gothic pier. Keep them strictly
     // within the existing shaft height, so low ceilings are unaffected.
     if(shaftHigh-shaftLow>1.65){
      for(int collar=0;collar<2;++collar){
       const double z=shaftLow+(shaftHigh-shaftLow)*(collar==0?.30:.70);
       const double halfWidth=.205;
       const sector::V raised=front+inward*.052;
       // Dark undercut, wide stone band and bright bevel are separate
       // layers, making the detail legible at normal gameplay distances.
       glColor3f(.105f,.14f,.18f);
       wallBatch.begin(GL_QUADS);
       v(raised-along*halfWidth,z-.065);
       v(raised+along*halfWidth,z-.065);
       v(raised+along*halfWidth,z+.075);
       v(raised-along*halfWidth,z+.075);

       glColor3f(.38f,.405f,.43f);
       wallBatch.begin(GL_QUADS);
       v(raised-along*halfWidth,z-.040);
       v(raised+along*halfWidth,z-.040);
       v(raised+along*halfWidth,z+.050);
       v(raised-along*halfWidth,z+.050);

       glColor3f(.53f,.535f,.52f);
       wallBatch.begin(GL_QUADS);
       v(raised-along*halfWidth,z+.045);
       v(raised+along*halfWidth,z+.045);
       v(raised+along*halfWidth,z+.060);
       v(raised-along*halfWidth,z+.060);

      }
     }
     // v2.113: broad chamfered plinth relief connects the shaft visually
     // to its existing stepped base without modifying walkable geometry.
     if(shaftHigh-shaftLow>.95){
      const sector::V raised=front+inward*.044;
      glColor3f(.42f,.435f,.44f);
      wallBatch.begin(GL_QUADS);
      v(raised-along*.205,shaftLow+.065);
      v(raised+along*.205,shaftLow+.065);
      v(raised+along*.18,shaftLow+.19);
      v(raised-along*.18,shaftLow+.19);

      glColor3f(.16f,.19f,.22f);
      wallBatch.begin(GL_QUADS);
      v(raised-along*.18,shaftLow+.19);
      v(raised+along*.18,shaftLow+.19);
      v(raised+along*.18,shaftLow+.21);
      v(raised-along*.18,shaftLow+.21);

     }
     glColor3f(.12f,.17f,.22f);
     wallBatch.begin(GL_QUADS);
     v(rr,base+.12);v(back+along*shaftHalf,base+.12);
     v(back+along*shaftHalf,pilasterTop);v(rr,pilasterTop);

     // Two offset courses form a capital below the arch springing.
     for(int course=0;course<2;++course){
      const double z=pilasterTop-.27+course*.16;
      const double w=.24-course*.035;
      glColor3f(.39f-course*.05f,.42f-course*.05f,.46f-course*.05f);
      wallBatch.begin(GL_QUADS);
      v(front-along*w,z);v(front+along*w,z);
      v(front+along*w,z+.11);v(front-along*w,z+.11);

     }
     // v2.112: paired carved leaf diamonds on the upper capital, aligned
     // with the pier rather than floating in front of the wall.
     if(pilasterTop>base+1.15){
      const double crest=pilasterTop-.035;
      for(int leaf=-1;leaf<=1;leaf+=2){
       const sector::V centerLeaf=front+along*(leaf*.105)+inward*.028;
       glColor3f(.19f,.23f,.27f);
       wallBatch.begin(GL_QUADS);
       v(centerLeaf-along*.055,crest);
       v(centerLeaf,crest-.065);
       v(centerLeaf+along*.055,crest);
       v(centerLeaf,crest+.065);

       glColor3f(.52f,.53f,.52f);
       wallBatch.begin(GL_TRIANGLES);
       v(centerLeaf-along*.036,crest);
       v(centerLeaf,crest+.046);
       v(centerLeaf,crest);

      }
     }
    }
    // v1.92: the shaft's base and capital receive stepped, shallow
    // stone plinths; they remain on the same bay axes and inside the room.
    for(int side=-1;side<=1;side+=2){
     const sector::V axis=center+along*(side*half);
     for(int tier=0;tier<2;++tier){
      const double low=tier==0?base+.08:pilasterTop-.16;
      const double high=low+(tier==0?.17:.12);
      const double width=tier==0?.29:.265;
      const sector::V front=axis+inward*(tier==0?.565:.55);
      const sector::V rear=axis+inward*.17;
      glColor3f(tier==0?.32f:.42f,tier==0?.35f:.43f,tier==0?.39f:.44f);
      wallBatch.begin(GL_QUADS);
      v(front-along*width,low);v(front+along*width,low);
      v(front+along*width,high);v(front-along*width,high);
      glColor3f(.15f,.19f,.23f);
      v(front+along*width,low);v(rear+along*width,low);
      v(rear+along*width,high);v(front+along*width,high);

     }
    }
    // v1.01.0: paired upper-tier piers continue the load path from each
    // arcade pilaster to the shared vault springline. They use the SAME
    // bay axes and avoid changing portals or collision geometry.
    if(vaultSpring>pilasterTop+.42){
     for(int side=-1;side<=1;side+=2){
      const sector::V axis=center+along*(side*half);
      const sector::V front=axis+inward*.43;
      const sector::V rear=axis+inward*.15;
      const double pierHalf=.13;
      const double lower=pilasterTop-.05,upper=vaultSpring-.14;
      glColor3f(.27f,.32f,.38f);
      wallBatch.begin(GL_QUADS);
      v(front-along*pierHalf,lower);v(front+along*pierHalf,lower);
      v(front+along*pierHalf,upper);v(front-along*pierHalf,upper);
      glColor3f(.13f,.17f,.22f);
      v(front+along*pierHalf,lower);v(rear+along*pierHalf,lower);
      v(rear+along*pierHalf,upper);v(front+along*pierHalf,upper);

      // The cap visually receives the vault rib without protruding through it.
      glColor3f(.38f,.41f,.45f);
      const double capHalf=.22;
      wallBatch.begin(GL_QUADS);
      v(front-along*capHalf,upper-.11);v(front+along*capHalf,upper-.11);
      v(front+along*capHalf,upper);v(front-along*capHalf,upper);

     }
    }
    // Layered pointed interior and warm/cool pools of light across adjacent stone.
    const bool cyan=((theme>>(bi+wi)%16)&1u)==0;
    glColor3f(cyan?.035f:.27f,cyan?.13f:.085f,cyan?.20f:.025f);
    sector::V a=center-along*(half*.78)+inward*.035;
    sector::V b=center+along*(half*.78)+inward*.035;
    // v1.86: A backed blind arcade rather than a free-standing black doorway.
    // The full masonry panel lies just proud of the solid wall; the narrower
    // lancet is a shallow dark relief, never a hole or an opening in collision.
    const sector::V depth=inward*.30;
    const sector::V panelCenter=center+inward*.285;
    const double panelLow=base+.24;
    const double panelHigh=std::min(apex-.38,r.ceil-.72);
    if(panelHigh>panelLow+.5){
     glColor3f(.19f,.235f,.29f);
     wallBatch.begin(GL_QUADS);
     v(panelCenter-along*(half*.83),panelLow);
     v(panelCenter+along*(half*.83),panelLow);
     v(panelCenter+along*(half*.83),panelHigh);
     v(panelCenter-along*(half*.83),panelHigh);

     // v1.88: staggered, bounded masonry blocks break up the former flat panel.
     // Every course is drawn just in front of its solid backing, with visible
     // mortar joints and restrained alternating stone values.
     const double panelHalf=half*.81;
     const double courseHeight=(panelHigh-panelLow)/9.;
     for(int course=0;course<9;++course){
      const double z0=panelLow+course*courseHeight+.018;
      const double z1=panelLow+(course+1)*courseHeight-.020;
      const int blocks=4;
      for(int block=0;block<blocks;++block){
       // v1.93: offset alternating courses to break the tiled-grid appearance.
       const double cell=2*panelHalf/blocks;
       const double shift=(course%2 ? cell*.5 : 0.);
       const double left=std::max(-panelHalf,-panelHalf+cell*block+shift+.018);
       const double right=std::min(panelHalf,-panelHalf+cell*(block+1)+shift-.018);
       if(right<=left)continue;
       // v1.98: deterministic block-level warm/cool stone variation;
       // never change geometry, collision or the bay's wall-facing direction.
       const unsigned stoneHash=unsigned(course*37+block*71+int(theme&15u)*13);
       const float shade=.76f+.055f*float(stoneHash%5u);
       const float warmth=(stoneHash&1u)?.014f:-.008f;
       glColor3f(.235f*shade+warmth,.275f*shade,.315f*shade-warmth*.5f);
       wallBatch.begin(GL_QUADS);
       v(panelCenter+along*left+inward*.012,z0);
       v(panelCenter+along*right+inward*.012,z0);
       v(panelCenter+along*right+inward*.012,z1);
       v(panelCenter+along*left+inward*.012,z1);

      }
     }
    }
    // v2.20: remove the detached central plaque entirely. It was emitted
    // independently of cathedralBayType, so it overlapped alcoves and tracery.
    // Wall features below now have a single type-specific owner.
    // v1.199: solid-backed inset coffer fields. The recess is an optical
    // depth step: rear masonry at 0.297, raised flanking piers at 0.365.
    // It never opens a hole in the sector wall or changes collision.
    if(panelHigh>panelLow+1.4){
     const sector::V rear=center+inward*.297;
     const sector::V raised=center+inward*.365;
     const double fieldBottom=panelLow+.42;
     const double fieldTop=panelHigh-.48;
     const double fieldHalf=half*.59;
     for(int field=-1;field<=1;++field){
      const double lateral=field*fieldHalf*.61;
      const double width=fieldHalf*.255;
      const sector::V inset=rear+along*lateral;
      glColor3f(.095f,.135f,.18f);
      wallBatch.begin(GL_QUADS);
      v(inset-along*width,fieldBottom);v(inset+along*width,fieldBottom);
      v(inset+along*width,fieldTop);v(inset-along*width,fieldTop);
      const sector::V trim=raised+along*lateral;
      glColor3f(.34f,.385f,.43f);
      wallBatch.begin(GL_QUADS);
      v(trim-along*(width+.045),fieldBottom-.08);v(trim-along*(width-.025),fieldBottom-.08);
      v(trim-along*(width-.025),fieldTop+.08);v(trim-along*(width+.045),fieldTop+.08);
      v(trim+along*(width-.025),fieldBottom-.08);v(trim+along*(width+.045),fieldBottom-.08);
      v(trim+along*(width+.045),fieldTop+.08);v(trim+along*(width-.025),fieldTop+.08);

     }
    }
    // v2.05: coffer side returns produce real parallax in normal gameplay.
    if(panelHigh>panelLow+1.4){
     const double low=panelLow+.42, high=panelHigh-.48;
     const double fieldHalf=half*.59;
     for(int field=-1;field<=1;++field){
      const sector::V station=center+along*(field*fieldHalf*.61);
      const double width=fieldHalf*.255;
      const sector::V back=station+inward*.297;
      const sector::V front=station+inward*.385;
      glColor3f(.095f,.115f,.145f);
      wallBatch.begin(GL_QUADS);
      v(back-along*width,low);v(front-along*width,low);
      v(front-along*width,high);v(back-along*width,high);

      glColor3f(.29f,.345f,.39f);
      wallBatch.begin(GL_QUADS);
      v(back+along*width,low);v(front+along*width,low);
      v(front+along*width,high);v(back+along*width,high);

      glColor3f(.39f,.43f,.46f);
      wallBatch.begin(GL_QUADS);
      v(back-along*width,high);v(back+along*width,high);
      v(front+along*width,high);v(front-along*width,high);

     }
    }
    // v1.201: deterministic directional material shading. Each coffer
    // receives a shaded lower return and a cool upper lip to make its
    // depth legible without changing the backing or dynamic light state.
    if(panelHigh>panelLow+1.4){
     const sector::V insetFace=center+inward*.379;
     const double low=panelLow+.40, high=panelHigh-.46;
     const double fieldHalf=half*.59;
     for(int field=-1;field<=1;++field){
      const sector::V station=insetFace+along*(field*fieldHalf*.61);
      const double width=fieldHalf*.28;
      const float variance=.88f+.04f*float((bi+field+3)%3);
      glColor3f(.105f*variance,.15f*variance,.195f*variance);
      wallBatch.begin(GL_QUADS);
      v(station-along*width,low);v(station+along*width,low);
      v(station+along*width,low+.075);v(station-along*width,low+.075);

      glColor3f(.42f*variance,.45f*variance,.48f*variance);
      wallBatch.begin(GL_QUADS);
      v(station-along*width,high-.06);v(station+along*width,high-.06);
      v(station+along*width,high);v(station-along*width,high);

     }
    }
    // v1.96: layered horizontal masonry shelves in the blind bay. All faces
    // remain room-facing and inside the existing solid-wall footprint.
    if(panelHigh>panelLow+1.2){
     const sector::V shelfFront=center+inward*.345;
     for(int course=2;course<=6;course+=2){
      const double z=panelLow+(panelHigh-panelLow)*double(course)/9.;
      const double width=half*.77;
      glColor3f(.12f,.17f,.22f);
      wallBatch.begin(GL_QUADS);
      v(shelfFront-along*width,z-.055);v(shelfFront+along*width,z-.055);
      v(shelfFront+along*width,z-.015);v(shelfFront-along*width,z-.015);

      glColor3f(.36f,.40f,.44f);
      wallBatch.begin(GL_QUADS);
      v(shelfFront-along*width,z);v(shelfFront+along*width,z);
      v(shelfFront+along*width,z+.042);v(shelfFront-along*width,z+.042);

     }
    }
    // v2.109: Restore the cut-stone ashlar rhythm on backed Gothic bays.
    // These short, staggered joints are decorative relief on the room-facing
    // wall; they do not cut openings, alter collision or cross a portal.
    if(panelHigh>panelLow+1.45 && half>.48 &&
       std::isfinite(panelLow) && std::isfinite(panelHigh)){
     const sector::V jointFace=center+inward*.348;
     const double jointHalf=half*.73;
     constexpr int courses=7;
     for(int course=1;course<courses;++course){
      const double bottom=panelLow+(panelHigh-panelLow)*course/courses+.075;
      const double top=panelLow+(panelHigh-panelLow)*(course+1)/courses-.085;
      if(top<=bottom)continue;
      const int joints=(course%2==0)?3:2;
      glColor3f(.16f,.19f,.21f);
      for(int joint=1;joint<=joints;++joint){
       const double offset=-jointHalf+2.*jointHalf*joint/(joints+1);
       const sector::V at=jointFace+along*offset;
       segment(at,bottom,at,top,.014);
      }
     }
    }
    // v1.90: a narrow projecting border and a recessed shadow course give
    // the blind masonry bay real depth without removing its solid backing.
    if(panelHigh>panelLow+.5){
     const double borderHalf=half*.85;
     const sector::V borderFace=center+inward*.335;
     glColor3f(.36f,.38f,.40f);
     wallBatch.begin(GL_QUADS);
     v(borderFace-along*borderHalf,panelLow-.10);v(borderFace+along*borderHalf,panelLow-.10);
     v(borderFace+along*borderHalf,panelLow+.035);v(borderFace-along*borderHalf,panelLow+.035);
     v(borderFace-along*borderHalf,panelHigh-.035);v(borderFace+along*borderHalf,panelHigh-.035);
     v(borderFace+along*borderHalf,panelHigh+.10);v(borderFace-along*borderHalf,panelHigh+.10);

     glColor3f(.14f,.19f,.24f);
     for(int side=-1;side<=1;side+=2){
      const sector::V edge=borderFace+along*(side*borderHalf);
      wallBatch.begin(GL_QUADS);
      v(edge-along*(side*.055),panelLow);v(edge+along*(side*.055),panelLow);
      v(edge+along*(side*.055),panelHigh);v(edge-along*(side*.055),panelHigh);

     }
    }
    // Restrained pointed lancet inset, bounded by its masonry surround.
    // v1.87: no solid triangular void: the wall remains backed by masonry.
    // Only the narrow lancet tracer and stone frame project forward.
    // v0.95: stepped three-dimensional lancet surround. The inner dark face
    // is set behind the stone frame, while visible returns bridge both depths.
    // All geometry is decorative and only generated on solid cathedral walls.
    const sector::V revealFront=center+inward*.39;
    const sector::V revealBack=center+inward*.295;
    const double revealBase=base+1.12;
    const double revealTop=apex-.64;
    const double revealHalf=half*.70;
    const double frameWidth=std::min(.19,revealHalf*.24);
    if(revealTop>revealBase+.55 && revealHalf>frameWidth*2.){
     const sector::V frontL=revealFront-along*revealHalf;
     const sector::V frontR=revealFront+along*revealHalf;
     const sector::V backL=revealBack-along*(revealHalf-frameWidth);
     const sector::V backR=revealBack+along*(revealHalf-frameWidth);
     // A dark inset surface, then three visible masonry returns.
     // v1.87: masonry behind the recess, not a black portal-shaped polygon.
     glColor3f(.23f,.275f,.33f);
     wallBatch.begin(GL_QUADS);
     v(backL,revealBase+.10);v(backR,revealBase+.10);
     v(backR,revealTop-.12);v(backL,revealTop-.12);

     glColor3f(.18f,.22f,.28f);
     wallBatch.begin(GL_QUADS);
     v(frontL,revealBase);v(backL,revealBase+.10);
     v(backL,revealTop-.12);v(frontL,revealTop);
     v(backR,revealBase+.10);v(frontR,revealBase);
     v(frontR,revealTop);v(backR,revealTop-.12);
     v(frontL,revealBase);v(frontR,revealBase);
     v(backR,revealBase+.10);v(backL,revealBase+.10);

     // Faceted stone jambs and a raised pointed head, visibly proud of inset.
     glColor3f(.35f,.38f,.42f);
     for(int side=-1;side<=1;side+=2){
      const sector::V outer=revealFront+along*(side*revealHalf);
      const sector::V inner=revealFront+along*(side*(revealHalf-frameWidth));
      wallBatch.begin(GL_QUADS);
      v(outer,revealBase);v(inner,revealBase);
      v(inner,revealTop-.12);v(outer,revealTop);
      wallBatch.begin(GL_QUADS);
      v(outer,revealTop);v(inner,revealTop-.12);
      v(revealFront,revealTop+.30);v(revealFront,revealTop+.30+frameWidth);
     }
     glColor3f(.47f,.45f,.40f);
     wallBatch.begin(GL_QUADS);
     v(frontL-along*.08,revealBase-.10);v(frontR+along*.08,revealBase-.10);
     v(frontR+along*.08,revealBase+.08);v(frontL-along*.08,revealBase+.08);

    }
    // v2.03: coherent stone/metal material language on the blind arcade:
    // paired vertical stone ribs share the panel's top and bottom elevations.
    if(panelHigh>panelLow+1.0){
     const sector::V ribFace=center+inward*.425;
     const double ribHalf=half*.77;
     for(int side=-1;side<=1;side+=2){
      const sector::V anchor=ribFace+along*(side*ribHalf);
      glColor3f(.40f,.42f,.43f);
      segment(anchor,panelLow,anchor,panelHigh,.095);
      glColor3f(.16f,.20f,.26f);
      segment(anchor-inward*.07,panelLow,anchor-inward*.07,panelHigh,.028);
     }
    }
    // v2.08: solid-wall cathedral bays have distinct visual identities.
    const int cathedralBayType=(int(wi)*3+bi*5+int(theme&7u))%4;
    // v2.20: blind relief is masonry on the backing plane, NOT a separate
    // floating rectangular slab. It shares the backing's orientation/depth.
    if(cathedralBayType==0 && panelHigh>panelLow+1.0){
     const sector::V relief=center+inward*.311;
     const double bottom=panelLow+.36,upper=panelHigh-.42;
     const double extent=half*.53;
     for(int course=1;course<8;++course){
      const double z=bottom+(upper-bottom)*course/8.;
      glColor3f(.30f,.35f,.39f);
      segment(relief-along*extent,z,relief+along*extent,z,.022);
     }
     glColor3f(.42f,.39f,.32f);
     segment(relief-along*extent,bottom,relief+along*extent,bottom,.055);
     for(int side=-1;side<=1;side+=2){
      const sector::V jamb=relief+along*(side*extent);
      glColor3f(.34f,.38f,.41f);
      segment(jamb,bottom,jamb,upper,.038);
     }
    }
    // v2.59.216: monumental wall-bay composition. Solid-wall guard above
    // ensures these architectural reliefs cannot cover a door or portal.
    // Two distinct bay motifs prevent endless identical gothic windows.
    if(cathedralBayType==1 && panelHigh>panelLow+3.0){
     const double low=panelLow+.60,high=panelHigh-.48;
     const double insetHalf=half*.58;
     const sector::V rear=center+inward*.325;
     const sector::V front=center+inward*.475;
     glColor3f(.10f,.14f,.19f);
     wallBatch.begin(GL_QUADS);
     v(rear-along*insetHalf,low);v(rear+along*insetHalf,low);
     v(rear+along*insetHalf,high);v(rear-along*insetHalf,high);

     // v2.281: a blind bay is masonry, not a large unbroken black
     // rectangle. Add a recessed ashlar grid directly on its existing
     // solid-wall backing, below the projecting stone jambs.
     const double bayHeight=high-low;
     if(bayHeight>1.0 && insetHalf>.22){
      glColor3f(.22f,.255f,.28f);
      for(int course=1;course<9;++course){
       const double z=low+bayHeight*double(course)/9.0;
       const sector::V line=rear+inward*.004;
       wallBatch.begin(GL_QUADS);
       v(line-along*insetHalf,z-.013);v(line+along*insetHalf,z-.013);
       v(line+along*insetHalf,z+.013);v(line-along*insetHalf,z+.013);

      }
      // Staggered vertical joints break the otherwise repeated wallpaper.
      glColor3f(.14f,.17f,.20f);
      for(int course=0;course<9;++course){
       const double bottom=low+bayHeight*double(course)/9.0+.02;
       const double top=low+bayHeight*double(course+1)/9.0-.02;
       if(top<=bottom)continue;
       for(int joint=-1;joint<=1;++joint){
        const double x=insetHalf*(double(joint)*.48+(course%2?.22:0.));
        if(std::abs(x)>insetHalf-.06)continue;
        const sector::V mark=rear+inward*.006+along*x;
        wallBatch.begin(GL_QUADS);
        v(mark-along*.009,bottom);v(mark+along*.009,bottom);
        v(mark+along*.009,top);v(mark-along*.009,top);

       }
      }
     }
     // Deep sculptural frame: illuminated vertical stone jambs and crown.
     for(int side=-1;side<=1;side+=2){
      const sector::V edge=center+along*(side*insetHalf);
      glColor3f(.52f,.43f,.30f);
      wallBatch.begin(GL_QUADS);
      v(edge+inward*.34,low);v(edge+inward*.49,low);
      v(edge+inward*.49,high);v(edge+inward*.34,high);

     }
     glColor3f(.42f,.38f,.32f);
     wallBatch.begin(GL_QUADS);
     v(front-along*(insetHalf+.12),high-.18);v(front+along*(insetHalf+.12),high-.18);
     v(front+along*(insetHalf+.12),high+.07);v(front-along*(insetHalf+.12),high+.07);

     // Tall bronze-and-azure heraldic hanging creates a readable focal point.
     const sector::V cloth=center+inward*.400;
     const double clothHalf=std::min(insetHalf*.34,.42);
     glColor3f(.12f,.20f,.27f);
     wallBatch.begin(GL_QUADS);
     v(cloth-along*clothHalf,low+.55);v(cloth+along*clothHalf,low+.55);
     v(cloth+along*clothHalf,high-.40);v(cloth-along*clothHalf,high-.40);

     glColor3f(.44f,.34f,.22f);
     wallBatch.begin(GL_QUADS);
     v(cloth-along*.065,low+.65);v(cloth+along*.065,low+.65);
     v(cloth+along*.065,high-.51);v(cloth-along*.065,high-.51);

    }
    // v2.12: an alcove has visible rear masonry, lateral reveals and a sill.
    // All geometry remains on a solid wall; this is NOT a door or portal.
    if((cathedralBayType==2 || cathedralBayType==3) && panelHigh>panelLow+1.0){
     const double low=panelLow+.50,high=panelHigh-.60;
     const double width=half*(cathedralBayType==3?.61:.48);
     const sector::V rear=center+inward*.305;
     const sector::V front=center+inward*.455;
     glColor3f(cathedralBayType==3?.15f:.22f,cathedralBayType==3?.19f:.27f,cathedralBayType==3?.24f:.32f);
     wallBatch.begin(GL_QUADS);
     v(rear-along*width,low);v(rear+along*width,low);
     v(rear+along*width,high);v(rear-along*width,high);

     // Visible stone courses on the back wall prevent a void-like appearance.
     for(int course=1;course<7;++course){
      const double z=low+(high-low)*course/7.;
      glColor3f(.28f,.33f,.37f);
      segment(rear-along*width,z,rear+along*width,z,.023);
     }
     for(int side=-1;side<=1;side+=2){
      const sector::V edge=along*(side*width);
      glColor3f(side<0?.11f:.31f,side<0?.16f:.35f,side<0?.21f:.39f);
      wallBatch.begin(GL_QUADS);
      v(rear+edge,low);v(front+edge,low);
      v(front+edge,high);v(rear+edge,high);

     }
     glColor3f(.44f,.40f,.33f);
     wallBatch.begin(GL_QUADS);
     v(rear-along*width,low);v(rear+along*width,low);
     v(front+along*width,low);v(front-along*width,low);

     glColor3f(.34f,.39f,.43f);
     wallBatch.begin(GL_QUADS);
     v(rear-along*width,high);v(rear+along*width,high);
     v(front+along*width,high);v(front-along*width,high);

    }
    // v1.94: shallow, backed stone tracery divides the broad blind bay into
    // slender vertical fields; this is decorative, not a portal opening.
    if(cathedralBayType==1 && panelHigh>panelLow+1.0){
     const sector::V tracer=center+inward*.365;
     glColor3f(.33f,.37f,.42f);
     for(int lane=-1;lane<=1;++lane){
      const sector::V pos=tracer+along*(lane*half*.34);
      segment(pos,panelLow+.28,pos,panelHigh-.36,.035);
     }
     glColor3f(.18f,.25f,.32f);
     segment(tracer-along*(half*.70),panelHigh-.38,
             tracer+along*(half*.70),panelHigh-.38,.038);
    }
    // v2.117: backed Gothic lancet tracery. Every stone bar stays inside
    // the existing solid-wall blind bay; no doorway or portal is touched.
    // The three tall pointed lancets are individually framed, with a
    // quatrefoil rose above their springlines for a legible nave silhouette.
    if(cathedralBayType==1 && panelHigh-panelLow>3.15 && half>.70 &&
       std::isfinite(panelLow) && std::isfinite(panelHigh)){
     const double low=panelLow+.52;
     const double high=panelHigh-.48;
     const double span=high-low;
     const double spring=low+span*.72;
     const double tip=high-.12;
     const double laneStep=half*.38;
     const double laneHalf=std::min(half*.155,laneStep*.39);
     const sector::V face=center+inward*.505;
     // v2.282: this foreground backing is drawn AFTER the v2.281 ashlar
     // grid. Keep it visibly masonry-coloured instead of repainting the
     // entire blind bay near-black and obscuring its earlier stone courses.
     glColor3f(.19f,.23f,.26f);
     wallBatch.begin(GL_QUADS);
     v(face-along*(half*.64)-inward*.018,low);
     v(face+along*(half*.64)-inward*.018,low);
     v(face+along*(half*.64)-inward*.018,high);
     v(face-along*(half*.64)-inward*.018,high);

     // The near face must carry its own mortar grid: detailing drawn on
     // the deeper rear plane is occluded by this foreground quad.
     const double blindHalf=half*.64;
     const sector::V blindFace=face-inward*.014;
     for(int course=1;course<8;++course){
      const double z=low+(high-low)*double(course)/8.;
      glColor3f(.33f,.36f,.37f);
      wallBatch.begin(GL_QUADS);
      v(blindFace-along*blindHalf,z-.012);
      v(blindFace+along*blindHalf,z-.012);
      v(blindFace+along*blindHalf,z+.012);
      v(blindFace-along*blindHalf,z+.012);

     }
     // v2.283: mortar joints must be on the visible foreground face,
     // not on the rear panel hidden behind it. Stagger the joints across
     // eight courses; leave the three lancet axes unobstructed.
     if(blindHalf>.24 && high-low>1.0){
      const double courseHeight=(high-low)/8.0;
      const double jointHalf=std::min(.012,blindHalf*.016);
      const sector::V jointFace=face-inward*.012;
      glColor3f(.115f,.15f,.17f);
      for(int course=0;course<8;++course){
       const double z0=low+courseHeight*course+.023;
       const double z1=low+courseHeight*(course+1)-.023;
       if(z1<=z0)continue;
       for(int joint=-2;joint<=2;++joint){
        const double x=blindHalf*(joint*.37+(course%2?.18:0.));
        if(std::abs(x)>=blindHalf-.055)continue;
        const sector::V mark=jointFace+along*x;
        wallBatch.begin(GL_QUADS);
        v(mark-along*jointHalf,z0);v(mark+along*jointHalf,z0);
        v(mark+along*jointHalf,z1);v(mark-along*jointHalf,z1);

       }
      }
     }
     for(int lane=-1;lane<=1;++lane){
      const sector::V axis=face+along*(lane*laneStep);
      glColor3f(.45f,.46f,.43f);
      segment(axis-along*laneHalf,low,axis-along*laneHalf,spring,.042);
      segment(axis+along*laneHalf,low,axis+along*laneHalf,spring,.042);
      segment(axis-along*laneHalf,spring,axis,tip,.047);
      segment(axis+along*laneHalf,spring,axis,tip,.047);
      glColor3f(.23f,.27f,.30f);
      segment(axis-along*(laneHalf+.035),low+.08,
              axis+along*(laneHalf+.035),low+.08,.034);
     }
     // v2.119: a load-bearing blind-arcade frame surrounds the three lancets.
     // Restrict every member to this solid-backed bay: unlike portal trims,
     // these buttress-like jambs never project into an adjacent doorway.
     const double frameHalf=half*.69;
     const double frameBase=panelLow+.17;
     const double frameTop=high-.025;
     const sector::V frameFace=face+inward*.018;
     for(int side=-1;side<=1;side+=2){
      const sector::V jamb=frameFace+along*(side*frameHalf);
      glColor3f(.31f,.34f,.35f);
      segment(jamb,frameBase,jamb,frameTop,.095);
      glColor3f(.55f,.52f,.46f);
      segment(jamb+along*(side*.028),frameBase+.09,
              jamb+along*(side*.028),frameTop-.08,.033);
      // Paired impost blocks read as the springing of the outer blind arch.
      const double impost=low+span*.72;
      glColor3f(.43f,.43f,.40f);
      segment(jamb-along*.10,impost,jamb+along*.10,impost,.083);
     }
     // A continuous stepped plinth anchors the lancets to real masonry.
     // These bands remain below the pointed lights and inside the bay.
     glColor3f(.22f,.25f,.27f);
     segment(frameFace-along*frameHalf,frameBase,
             frameFace+along*frameHalf,frameBase,.105);
     glColor3f(.52f,.50f,.44f);
     segment(frameFace-along*frameHalf,frameBase+.115,
             frameFace+along*frameHalf,frameBase+.115,.045);
     // Deep-set stone spandrel ribs tie the outer jambs to the central crown.
     glColor3f(.38f,.40f,.39f);
     const double crownZ=high-.025;
     for(int side=-1;side<=1;side+=2){
      segment(frameFace+along*(side*frameHalf),low+span*.72,
              frameFace+along*(side*laneStep*.60),crownZ,.055);
     }
     // v2.120: three-dimensional blind-arcade archivolt and voussoirs.
     // All members are wall-owned, limited to the existing backed bay, and
     // remain above the lancet springline; never span a real portal opening.
     const double archivoltSpring=low+span*.735;
     const double archivoltApex=std::min(high-.035,archivoltSpring+span*.245);
     const double archHalf=frameHalf-.075;
     if(archHalf>laneStep+laneHalf && archivoltApex>archivoltSpring+.25){
      const sector::V archFace=frameFace+inward*.026;
      // Two nested stone orders give the blind arcade a deep Gothic profile.
      for(int order=0;order<2;++order){
       const double width=archHalf-order*.075;
       const double apex=archivoltApex-order*.095;
       glColor3f(order==0?.29f:.56f,order==0?.32f:.53f,order==0?.34f:.47f);
       for(int side=-1;side<=1;side+=2){
        const sector::V foot=archFace+along*(side*width);
        const sector::V tipPoint=archFace;
        segment(foot,archivoltSpring,tipPoint,apex,order==0?.090:.045);
       }
      }
      // Radial joints follow each slope; individual voussoirs are readable
      // without creating an opaque triangle over the inset lancets.
      glColor3f(.16f,.20f,.23f);
      for(int side=-1;side<=1;side+=2){
       for(int joint=1;joint<=5;++joint){
        const double t=double(joint)/6.;
        const double x=side*archHalf*(1.-t);
        const double z=archivoltSpring+(archivoltApex-archivoltSpring)*t;
        const sector::V at=archFace+along*x;
        segment(at-along*(side*.040),z-.036,
                at+along*(side*.040),z+.036,.016);
       }
      }
      // Crown boss and shadow underline are deliberately narrow, avoiding
      // a slab across the wall's recessed tracery.
      glColor3f(.61f,.57f,.49f);
      segment(archFace,archivoltApex-.10,archFace,archivoltApex+.005,.073);
     }
     // v2.121: pier-to-arch springer brackets and upper spandrel courses.
     // The brackets connect the blind arcade's heavy jambs to its pointed
     // archivolt, rather than leaving the two relief systems visually floating.
     // All geometry remains within the solid-backed bay's width and height.
     if(archHalf>laneStep+laneHalf && archivoltApex>archivoltSpring+.25){
      const sector::V springFace=frameFace+inward*.034;
      for(int side=-1;side<=1;side+=2){
       const sector::V jambTop=springFace+along*(side*frameHalf);
       const sector::V archFoot=springFace+along*(side*archHalf);
       glColor3f(.24f,.27f,.29f);
       segment(jambTop,archivoltSpring-.095,archFoot,archivoltSpring+.035,.090);
       glColor3f(.57f,.54f,.48f);
       segment(jambTop,archivoltSpring-.025,archFoot,archivoltSpring+.065,.032);
       // Three recessed joints articulate each triangular spandrel without
       // adding opaque faces that could cover the lancet openings.
       glColor3f(.20f,.24f,.27f);
       for(int course=1;course<=3;++course){
        const double t=double(course)/4.;
        const double z=archivoltSpring+(archivoltApex-archivoltSpring)*t;
        const double inner=archHalf*(1.-t)+.060;
        const double outer=frameHalf-.040;
        if(inner<outer-.055){
         segment(springFace+along*(side*inner),z,
                 springFace+along*(side*outer),z,.018);
        }
       }
      }
     }
     // v2.122: monumental stepped wall-bay cornice. The outermost courses
     // terminate inside the solid-backed panel, while the crown relief follows
     // the existing pointed arch instead of covering the recessed lancets.
     // Use bounded segment sizes to avoid long, floating architectural slabs.
     if(archHalf>laneStep+laneHalf && archivoltApex>archivoltSpring+.25 &&
        frameHalf>.50 && high-panelLow>2.5){
      const sector::V corniceFace=frameFace+inward*.012;
      const double corniceZ=std::min(panelHigh-.17,archivoltApex+.14);
      const double courseHalf=std::min(frameHalf,half*.68);
      if(corniceZ>archivoltApex+.055 && corniceZ<panelHigh-.08){
       // Broken-up horizontal courses read as individual ashlar stones.
       for(int course=0;course<2;++course){
        const double z=corniceZ+course*.065;
        if(z>=panelHigh-.06) break;
        const double inset=course*.055;
        const double extent=courseHalf-inset;
        const int blocks=6;
        for(int block=0;block<blocks;++block){
         const double x0=-extent+2.*extent*block/blocks+.014;
         const double x1=-extent+2.*extent*(block+1)/blocks-.014;
         if(x1<=x0) continue;
         glColor3f(course==0?.25f:.46f,course==0?.29f:.45f,
                   course==0?.31f:.41f);
         segment(corniceFace+along*x0,z,corniceFace+along*x1,z,
                 course==0?.048:.032);
        }
       }
      }
      // Short vertical stone ties connect the upper cornice to the archivolt.
      for(int side=-1;side<=1;side+=2){
       const double x=side*(archHalf*.64);
       const double archZ=archivoltSpring+(archivoltApex-archivoltSpring)*.36;
       const double top=std::min(corniceZ-.035,archZ+.23);
       if(top>archZ+.07){
        glColor3f(.39f,.40f,.37f);
        segment(corniceFace+along*x,archZ+.025,
                corniceFace+along*x,top,.040);
       }
      }
     }
     // v2.123: paired wall-owned pinnacles and a central carved crest.
     // The finials stay below the actual panel ceiling, and their entire
     // silhouette stays inside this solid-backed bay (never across portals).
     if(archHalf>laneStep+laneHalf && archivoltApex>archivoltSpring+.25 &&
        frameHalf>.58 && panelHigh-archivoltApex>.28){
      const sector::V pinnacleFace=frameFace+inward*.048;
      const double base=std::min(panelHigh-.23,archivoltApex+.055);
      const double tipLimit=panelHigh-.075;
      const double shaftTop=std::min(tipLimit-.15,base+.24);
      if(shaftTop>base+.085 && tipLimit>shaftTop+.08){
       for(int side=-1;side<=1;side+=2){
        const double x=side*std::min(frameHalf-.12,archHalf*.82);
        const sector::V post=pinnacleFace+along*x;
        // Stepped pedestal, recessed vertical groove, and tapered cap.
        glColor3f(.23f,.27f,.30f);
        segment(post-along*.10,base,post+along*.10,base,.070);
        glColor3f(.47f,.46f,.42f);
        segment(post,base+.025,post,shaftTop,.068);
        glColor3f(.19f,.24f,.28f);
        segment(post+inward*.010,base+.045,post+inward*.010,shaftTop-.018,.018);
        glColor3f(.58f,.55f,.47f);
        segment(post-along*.075,shaftTop,post+along*.075,shaftTop,.043);
        const double peak=std::min(tipLimit,shaftTop+.15);
        segment(post-along*.070,shaftTop,post,peak,.037);
        segment(post+along*.070,shaftTop,post,peak,.037);
       }
       // Small central crest is below the ceiling and doesn't cover tracery.
       const sector::V crest=pinnacleFace;
       const double crestBase=std::min(base+.015,tipLimit-.10);
       const double crestPeak=std::min(tipLimit,crestBase+.095);
       if(crestPeak>crestBase+.035){
        glColor3f(.48f,.46f,.41f);
        segment(crest-along*.085,crestBase,crest,crestPeak,.032);
        segment(crest+along*.085,crestBase,crest,crestPeak,.032);
       }
      }
     }
     // v2.124: wall-owned fan-tracery ribs and paired arch shoulder braces.
     // These are raised open stone members, not opaque polygons: the
     // existing lancets remain readable and no new doorway is occluded.
     if(archHalf>laneStep+laneHalf && archivoltApex>archivoltSpring+.25 &&
        frameHalf>.60 && panelHigh>archivoltApex+.15){
      const sector::V reliefFace=frameFace+inward*.060;
      const double fanBase=archivoltSpring+.055;
      const double fanTop=std::min(panelHigh-.095,archivoltApex+.045);
      if(fanTop>fanBase+.20){
       // Each fan is anchored to a real outer pier and ends within its bay.
       for(int side=-1;side<=1;side+=2){
        const double footX=side*(frameHalf-.075);
        const sector::V foot=reliefFace+along*footX;
        for(int rib=0;rib<3;++rib){
         const double t=double(rib+1)/4.;
         const double endX=side*(archHalf*(1.-t*.73));
         const double endZ=fanBase+(fanTop-fanBase)*(.37+.54*t);
         glColor3f(rib==1?.58f:.36f,rib==1?.55f:.39f,rib==1?.48f:.39f);
         segment(foot,fanBase,reliefFace+along*endX,endZ,.027);
        }
        // A short chamfered brace makes the springline meet the outer pier.
        const double braceX=side*(frameHalf-.11);
        glColor3f(.25f,.29f,.31f);
        segment(reliefFace+along*braceX,fanBase-.12,
                reliefFace+along*(side*(archHalf-.045)),fanBase+.075,.060);
       }
       // A narrow crown drop links the raised tracery to the arch boss.
       const double crownEnd=std::min(panelHigh-.08,fanTop+.075);
       if(crownEnd>archivoltApex+.025){
        glColor3f(.55f,.51f,.45f);
        segment(reliefFace,archivoltApex+.015,reliefFace,crownEnd,.030);
       }
      }
     }
     // v2.129: choose one coherent structural support composition per bay.
     // The v2.125-128 additions previously stacked four overlapping rib
     // assemblies at nearly identical positions, causing visual clutter,
     // z-fighting and unnecessary draw calls.  The broadest eligible bays
     // use the latest two-stage load path; smaller bays retain earlier work.
     const bool majorVaultLoadPath = frameHalf>.92 &&
       archHalf>laneStep+laneHalf && panelHigh>archivoltApex+.43 &&
       archivoltApex>archivoltSpring+.36;
     const bool flyingArchReturns = !majorVaultLoadPath && frameHalf>.85 &&
       archHalf>laneStep+laneHalf && panelHigh>archivoltApex+.34 &&
       archivoltApex>archivoltSpring+.32;
     const bool shoulderLattice = !majorVaultLoadPath && !flyingArchReturns &&
       frameHalf>.78 && archHalf>laneStep+laneHalf &&
       archivoltApex>archivoltSpring+.30 && panelHigh>archivoltApex+.27;
     // v2.125: bounded wall-to-vault impost bridge. This open structural
     // assembly connects the existing pier heads to the upper arcade while
     // leaving the backed lancet panels and doorway topology unchanged.
     // All endpoints are inside the wall bay and below its actual ceiling.
     if(!majorVaultLoadPath && !flyingArchReturns && !shoulderLattice &&
        frameHalf>.66 && panelHigh>archivoltApex+.32 &&
        archivoltSpring>low+.18){
      const sector::V bridgeFace=frameFace+inward*.072;
      const double bridgeZ=std::min(panelHigh-.18,archivoltApex+.19);
      const double seatZ=std::min(bridgeZ-.12,archivoltSpring+.08);
      if(bridgeZ>seatZ+.095 && seatZ>low+.12){
       const double outerX=std::min(frameHalf-.10,archHalf+.16);
       const double innerX=std::min(outerX-.12,archHalf*.57);
       if(innerX>.10){
        for(int side=-1;side<=1;side+=2){
         const sector::V outer=bridgeFace+along*(side*outerX);
         const sector::V inner=bridgeFace+along*(side*innerX);
         // A vertical wall-owned pier extension and a diagonal stone haunch.
         glColor3f(.34f,.36f,.35f);
         segment(outer,seatZ-.10,outer,bridgeZ,.070);
         glColor3f(.53f,.50f,.44f);
         segment(outer,bridgeZ,inner,seatZ,.058);
         // Thin impost cap reads as a separate carved limestone course.
         glColor3f(.60f,.57f,.49f);
         segment(outer-along*.075,bridgeZ,outer+along*.075,bridgeZ,.040);
        }
       }
      }
     }
     // v2.126: vaulted arcade shoulder lattice. Open stone braces link the
     // upper impost seats to the crown without covering the blind lancets.
     // The complete assembly is bounded to the existing solid-backed bay.
     if(shoulderLattice){
      const sector::V latticeFace=frameFace+inward*.082;
      const double topLimit=panelHigh-.115;
      const double footZ=archivoltSpring+.11;
      const double crownZ=std::min(topLimit,archivoltApex+.16);
      const double outerX=std::min(frameHalf-.14,archHalf+.11);
      if(crownZ>footZ+.22 && outerX>.35){
       for(int side=-1;side<=1;side+=2){
        const sector::V pier=latticeFace+along*(side*outerX);
        const sector::V mid=latticeFace+along*(side*(outerX*.54));
        // Two stepped diagonal flying ribs with a carved transverse tie.
        glColor3f(.27f,.31f,.32f);
        segment(pier,footZ,mid,crownZ-.09,.080);
        glColor3f(.55f,.52f,.46f);
        segment(pier,footZ+.045,mid,crownZ-.055,.037);
        glColor3f(.35f,.38f,.37f);
        segment(mid,crownZ-.09,latticeFace,crownZ,.058);
        glColor3f(.61f,.57f,.49f);
        segment(pier,footZ-.045,pier,footZ+.085,.085);
       }
       // Central vault-seat rosette: a small open diamond, not a filled face.
       const double half=.095;
       glColor3f(.64f,.60f,.52f);
       segment(latticeFace-along*half,crownZ-.02,latticeFace,crownZ+.085,.027);
       segment(latticeFace,crownZ+.085,latticeFace+along*half,crownZ-.02,.027);
       segment(latticeFace+along*half,crownZ-.02,latticeFace,crownZ-.125,.027);
       segment(latticeFace,crownZ-.125,latticeFace-along*half,crownZ-.02,.027);
      }
     }
     // v2.127: paired masonry flying-arch returns connect the decorative
     // wall impost to the upper vault shoulder.  This is an open framework:
     // it does not introduce an opaque panel over the lancets.  All stations
     // are derived from this solid-backed bay's existing bounded profile.
     if(flyingArchReturns){
      const sector::V returnFace=frameFace+inward*.098;
      const double capZ=std::min(panelHigh-.10,archivoltApex+.24);
      const double seatZ=archivoltSpring+.045;
      const double outerX=std::min(frameHalf-.17,archHalf+.14);
      const double innerX=outerX*.48;
      if(capZ>seatZ+.30 && innerX>.18){
       for(int side=-1;side<=1;side+=2){
        const sector::V outer=returnFace+along*(side*outerX);
        const sector::V inner=returnFace+along*(side*innerX);
        const sector::V crown=returnFace+along*(side*.075);
        // Broad load-bearing shoulder and narrower beveled facing.
        glColor3f(.26f,.29f,.30f);
        segment(outer,seatZ,inner,capZ-.085,.091);
        glColor3f(.54f,.52f,.47f);
        segment(outer,seatZ+.035,inner,capZ-.055,.038);
        glColor3f(.33f,.35f,.34f);
        segment(inner,capZ-.085,crown,capZ,.060);
        // Separate impost and cap courses make each springing point legible.
        glColor3f(.60f,.56f,.48f);
        segment(outer-along*.085,seatZ,outer+along*.085,seatZ,.042);
        segment(inner-along*.065,capZ-.07,inner+along*.065,capZ-.07,.035);
       }
       // Open crown tie: avoids introducing a solid roof-blocking triangle.
       glColor3f(.49f,.47f,.42f);
       segment(returnFace-along*.075,capZ,returnFace+along*.075,capZ,.044);
      }
     }
     // v2.128: bounded tiered vault-to-wall load path.  The upper pier
     // extension is capped by a continuous, open stone tie, and its two
     // diagonal branches meet the arch shoulders at matching elevations.
     // No opaque triangle is emitted: the lancet tracery stays unobscured.
     if(majorVaultLoadPath){
      const sector::V tieFace=frameFace+inward*.114;
      const double upperZ=std::min(panelHigh-.14,archivoltApex+.29);
      const double lowerZ=archivoltSpring+.10;
      const double spanX=std::min(frameHalf-.19,archHalf+.15);
      if(upperZ>lowerZ+.35 && spanX>.48){
       // Use the actual bay width to vary the spacing without randomness or
       // changing room topology.  The same wall always generates the same ribs.
       const double kneeX=spanX*.61;
       const double kneeZ=lowerZ+(upperZ-lowerZ)*.64;
       for(int side=-1;side<=1;side+=2){
        const sector::V seat=tieFace+along*(side*spanX);
        const sector::V knee=tieFace+along*(side*kneeX);
        const sector::V crown=tieFace+along*(side*.10);
        glColor3f(.29f,.32f,.33f);
        segment(seat,lowerZ,knee,kneeZ,.078);
        segment(knee,kneeZ,crown,upperZ,.063);
        // Narrow inset relief follows the same load path.
        glColor3f(.61f,.57f,.49f);
        segment(seat,lowerZ+.035,knee,kneeZ+.022,.027);
        segment(knee,kneeZ+.022,crown,upperZ+.012,.023);
        // Two impost courses visibly seat the arch on the wall pier.
        glColor3f(.47f,.45f,.40f);
        segment(seat-along*.085,lowerZ-.055,seat+along*.085,lowerZ-.055,.045);
        glColor3f(.63f,.59f,.50f);
        segment(seat-along*.072,lowerZ+.045,seat+along*.072,lowerZ+.045,.033);
       }
       glColor3f(.52f,.49f,.43f);
       segment(tieFace-along*.10,upperZ,tieFace+along*.10,upperZ,.045);
      }
     }
     // v2.118: paired carved tracery transoms and pointed inner mullions.
     // Their spans are derived from each lancet's own bounds, so adjacent
     // panels cannot bridge across a door, arch opening, or neighboring bay.
     // Drawn in the existing wall-owned decorative pass (normal gameplay).
     for(int lane=-1;lane<=1;++lane){
      const sector::V axis=face+along*(lane*laneStep);
      const double lowerTransom=low+span*.30;
      const double upperTransom=low+span*.52;
      const double innerHalf=laneHalf*.49;
      glColor3f(.37f,.39f,.37f);
      segment(axis-along*laneHalf,lowerTransom,
              axis+along*laneHalf,lowerTransom,.038);
      segment(axis-along*laneHalf,upperTransom,
              axis+along*laneHalf,upperTransom,.038);
      // Paired slender lights within each backed lancet.
      glColor3f(.50f,.49f,.44f);
      segment(axis,low+.10,axis,upperTransom,.026);
      segment(axis-along*innerHalf,upperTransom,
              axis,upperTransom+span*.10,.031);
      segment(axis+along*innerHalf,upperTransom,
              axis,upperTransom+span*.10,.031);
      // Recessed sill course ties the three stone frames into their bay.
      glColor3f(.24f,.27f,.28f);
      segment(axis-along*(laneHalf+.045),low+.15,
              axis+along*(laneHalf+.045),low+.15,.034);
     }
     // v2.118: a shallow hood mould follows the pointed tops of each
     // lancet, staying inside the solid-backed panel's vertical envelope.
     glColor3f(.55f,.53f,.47f);
     for(int lane=-1;lane<=1;++lane){
      const sector::V axis=face+along*(lane*laneStep);
      const double hoodHalf=laneHalf+.07;
      const double hoodSpring=spring+.07;
      const double hoodTip=std::min(high-.045,tip+.055);
      segment(axis-along*hoodHalf,hoodSpring,axis,hoodTip,.035);
      segment(axis+along*hoodHalf,hoodSpring,axis,hoodTip,.035);
     }
     // A faceted quatrefoil, kept between the lancet tips and crown.
     if(high-tip>.08 && laneStep>laneHalf*1.5){
      const double roseZ=low+span*.91;
      const double roseR=std::min(laneStep*.30,span*.07);
      glColor3f(.53f,.49f,.41f);
      for(int petal=0;petal<4;++petal){
       const double angle=petal*1.5707963267948966;
       const double dx=std::cos(angle)*roseR*.52;
       const double dz=std::sin(angle)*roseR*.52;
       const sector::V c=face+along*dx;
       for(int arc=0;arc<8;++arc){
        const double a=arc*6.283185307179586/8.;
        const double b=(arc+1)*6.283185307179586/8.;
        segment(c+along*(std::cos(a)*roseR*.48),roseZ+dz+std::sin(a)*roseR*.48,
                c+along*(std::cos(b)*roseR*.48),roseZ+dz+std::sin(b)*roseR*.48,.029);
       }
      }
     }
    }
    // Lancet mullion and raised stone sill create an actual relief silhouette.
    if(cathedralBayType==1){
    glColor3f(.38f,.42f,.48f);
    segment(center+depth,base+1.24,center+depth,apex-.82,.075);
    segment(a+depth,base+1.24,b+depth,base+1.24,.12);
    glColor3f(cyan?.035f:.25f,cyan?.24f:.11f,cyan?.37f:.035f);
    segment(center+depth-along*.33,base+roomHeight*.45,
            center+depth+along*.33,base+roomHeight*.45,.08);
    }
    // v0.87: pointed load-bearing bay arch, built from the SAME springline
    // elevation used by the roof mesh. Two faceted haunches terminate at a
    // central keystone, tying the masonry silhouette to the canopy perimeter.
    // Only solid walls receive this relief: no portal geometry is modified.
    const auto bayVault=cathedral::profile(r.ceil,base);
    const double archShoulder=shoulder;
    const double archApex=apex; // shared with arcade shafts and voussoirs
    const double archWidth=.19;
    const sector::V archFace=center+inward*.43;
    for(int side=-1;side<=1;side+=2){
     const sector::V start=archFace+along*(side*half);
     const sector::V crown=archFace;
     const int facets=7;
     for(int step=0;step<facets;++step){
      const double t0=double(step)/facets,t1=double(step+1)/facets;
      const auto archPoint=[&](double t){return start+(crown-start)*t;};
      const auto archZ=[&](double t){return archShoulder+(archApex-archShoulder)*(2*t-t*t);};
      const sector::V p0=archPoint(t0),p1=archPoint(t1);
      const double z0=archZ(t0),z1=archZ(t1);
      const sector::V outer0=p0-inward*(.43+cathedral::solidSeamOverlap);
      const sector::V outer1=p1-inward*(.43+cathedral::solidSeamOverlap);
      glColor3f(.33f,.37f,.43f);
      wallBatch.begin(GL_QUADS);
      v(p0,z0-archWidth);v(p1,z1-archWidth);v(p1,z1+archWidth);v(p0,z0+archWidth);

      glColor3f(.13f,.18f,.24f);
      wallBatch.begin(GL_QUADS);
      v(p0,z0-archWidth);v(p1,z1-archWidth);
      v(outer1,z1-archWidth);v(outer0,z0-archWidth);

     }
    }
    // v1.97: dimensional arch returns, following the SAME arch stations
    // as the front face. These are shallow decorative sides, not portals.
    for(int side=-1;side<=1;side+=2){
     const sector::V start=archFace+along*(side*half);
     for(int step=0;step<7;++step){
      const double t0=double(step)/7.,t1=double(step+1)/7.;
      const sector::V p0=start+(archFace-start)*t0;
      const sector::V p1=start+(archFace-start)*t1;
      const double z0=archShoulder+(archApex-archShoulder)*(2*t0-t0*t0);
      const double z1=archShoulder+(archApex-archShoulder)*(2*t1-t1*t1);
      glColor3f(.20f,.24f,.29f);
      wallBatch.begin(GL_QUADS);
      v(p0,z0+archWidth);v(p1,z1+archWidth);
      v(p1+inward*.10,z1+archWidth);v(p0+inward*.10,z0+archWidth);

     }
    }
    // v1.91: a second inset voussoir band reinforces the Gothic arch.
    // It follows the same shoulder/apex stations as the load-bearing band.
    for(int side=-1;side<=1;side+=2){
     const sector::V start=archFace+along*(side*half);
     const int facets=7;
     for(int step=0;step<facets;++step){
      const double t0=double(step)/facets,t1=double(step+1)/facets;
      const sector::V p0=start+(archFace-start)*t0+inward*.028;
      const sector::V p1=start+(archFace-start)*t1+inward*.028;
      const double z0=archShoulder+(archApex-archShoulder)*(2*t0-t0*t0);
      const double z1=archShoulder+(archApex-archShoulder)*(2*t1-t1*t1);
      // v1.95: each voussoir receives a bounded tonal gradient, emphasizing
      // faceting without increasing arch footprint or changing collision.
      const float shade=(step%2==0)?.46f:.37f;
      glColor3f(shade,shade*.94f,shade*.88f);
      wallBatch.begin(GL_QUADS);
      v(p0,z0+.065);v(p1,z1+.065);v(p1,z1+.145);v(p0,z0+.145);

     }
    }
    // v1.200: the arch-foot and pier-cap use a single bay station.
    // Both sides are anchored at +/- half, sharing the shoulder elevation.
    // This avoids independently spaced decorative caps drifting off the arch.
    const double baySpringStation=half;
    const double baySpringElevation=archShoulder;
    for(int side=-1;side<=1;side+=2){
     const sector::V anchor=archFace+along*(side*baySpringStation);
     const sector::V innerCap=anchor-inward*.065;
     glColor3f(.27f,.315f,.365f);
     wallBatch.begin(GL_QUADS);
     v(innerCap-along*.25,baySpringElevation-.35);
     v(innerCap+along*.25,baySpringElevation-.35);
     v(innerCap+along*.25,baySpringElevation-.23);
     v(innerCap-along*.25,baySpringElevation-.23);

     glColor3f(.42f,.43f,.44f);
     wallBatch.begin(GL_QUADS);
     v(anchor-along*.28,baySpringElevation-.23);
     v(anchor+along*.28,baySpringElevation-.23);
     v(anchor+along*.28,baySpringElevation-.13);
     v(anchor-along*.28,baySpringElevation-.13);

    }
    // v1.89: paired springing blocks physically connect arch feet to
    // pilaster capitals; stepped keystone remains centered above the bay.
    for(int side=-1;side<=1;side+=2){
     const sector::V foot=archFace+along*(side*half);
     glColor3f(.43f,.42f,.41f);
     wallBatch.begin(GL_QUADS);
     v(foot-along*.23,archShoulder-.25);
     v(foot+along*.23,archShoulder-.25);
     v(foot+along*.23,archShoulder+.09);
     v(foot-along*.23,archShoulder+.09);

     glColor3f(.23f,.28f,.33f);
     wallBatch.begin(GL_QUADS);
     v(foot-along*.23+inward*.012,archShoulder-.25);
     v(foot+along*.23+inward*.012,archShoulder-.25);
     v(foot+along*.23+inward*.012,archShoulder-.20);
     v(foot-along*.23+inward*.012,archShoulder-.20);

    }
    glColor3f(.48f,.46f,.43f);
    wallBatch.begin(GL_QUADS);
    v(archFace-along*.20,archApex-.12);v(archFace+along*.20,archApex-.12);
    v(archFace+along*.14,archApex+.14);v(archFace-along*.14,archApex+.14);

    // v2.59.329: replace the wide neon panel with a narrow, pointed
    // stained-glass lancet recessed into a substantial stone surround.
    // The wall remains solid and all details are purely visual.
    const double glassLow=base+roomHeight*.34;
    const double glassShoulder=base+roomHeight*.53;
    const double glassApex=base+roomHeight*.58;
    const double glassHalf=std::min(.24,half*.20);
    const sector::V glassFace=center+inward*.32;
    const sector::V stoneFace=center+inward*.38;
    glColor3f(.025f,.055f,.075f);
    wallBatch.begin(GL_QUADS);
    v(glassFace-along*glassHalf,glassLow);v(glassFace+along*glassHalf,glassLow);
    v(glassFace+along*glassHalf,glassShoulder);v(glassFace-along*glassHalf,glassShoulder);

    wallBatch.begin(GL_TRIANGLES);
    v(glassFace-along*glassHalf,glassShoulder);v(glassFace+along*glassHalf,glassShoulder);
    v(glassFace,glassApex);
    // Muted glass, deliberately narrow enough not to overpower masonry.
    glColor3f(cyan?.07f:.24f,cyan?.28f:.14f,cyan?.37f:.09f);
    wallBatch.begin(GL_QUADS);
    v(glassFace-along*.095,glassLow+.12);v(glassFace+along*.095,glassLow+.12);
    v(glassFace+along*.095,glassShoulder-.06);v(glassFace-along*.095,glassShoulder-.06);

    // Coursed surrounds and connected twin lancets. Every quad stays in
    // the existing solid-wall bay, at or behind the old .38 projection.
    // One submission for all stone, with bounded geometry and no new state.
    const unsigned windowSeed=static_cast<unsigned>(index)*73856093u ^
                              static_cast<unsigned>(wi)*19349663u ^
                              static_cast<unsigned>(bi)*83492791u;
    const auto stoneTone=[&](unsigned piece){
     unsigned grain=windowSeed ^ (piece*2654435761u);
     grain^=grain>>16;grain*=2246822519u;grain^=grain>>13;
     const float shade=.35f+.012f*float(grain&7u);
     glColor3f(shade*1.03f,shade,shade*.94f);
    };
    const auto windowQuad=[&](double l,double lo,double rr,double hi){
     v(stoneFace+along*l,lo);v(stoneFace+along*rr,lo);
     v(stoneFace+along*rr,hi);v(stoneFace+along*l,hi);
    };
    // A slope-normal ribbon leaves the pointed aperture open. Unlike the
    // old filled triangles its thickness is independent of arch steepness.
    const auto windowRib=[&](double x0,double z0,double x1,double z1,double width){
     const double dx=x1-x0,dz=z1-z0;
     const double scale=width/std::sqrt(dx*dx+dz*dz);
     const double nx=-dz*scale,nz=dx*scale;
     v(stoneFace+along*(x0+nx),z0+nz);
     v(stoneFace+along*(x1+nx),z1+nz);
     v(stoneFace+along*(x1-nx),z1-nz);
     v(stoneFace+along*(x0-nx),z0-nz);
    };
    wallBatch.begin(GL_QUADS);
    constexpr int jambCourses=5,headStones=4;
    for(int side=-1;side<=1;side+=2){
     const double jamb=side*(glassHalf+.045);
     for(int course=0;course<jambCourses;++course){
      const double low=glassLow-.06+(glassShoulder-glassLow+.06)*course/jambCourses;
      const double high=glassLow-.06+(glassShoulder-glassLow+.06)*(course+1)/jambCourses;
      stoneTone(unsigned(course+ (side+1)*13));
      windowQuad(jamb-.045,low+.004,jamb+.045,high-.004);
     }
     for(int stone=0;stone<headStones;++stone){
      const double t0=(stone+(stone? .035:0.))/headStones;
      const double t1=(stone+1-(stone+1<headStones? .035:0.))/headStones;
      stoneTone(unsigned(40+stone+(side+1)*7));
      windowRib(side*glassHalf*(1-t0),glassShoulder+(glassApex-glassShoulder)*t0,
                side*glassHalf*(1-t1),glassShoulder+(glassApex-glassShoulder)*t1,.045);
     }
    }
    // Sill bears both jambs. The mullion joins it to the shared inner crown;
    // two little pointed heads meet that crown and the outer jambs.
    stoneTone(70);
    windowQuad(-glassHalf-.12,glassLow-.15,glassHalf+.12,glassLow-.06);
    const double innerSpring=glassShoulder-.14;
    const double innerCrown=glassShoulder+.025;
    stoneTone(71);
    windowQuad(-.014,glassLow-.06,.014,innerCrown);
    for(int side=-1;side<=1;side+=2){
     const double middle=side*glassHalf*.5;
     windowRib(side*glassHalf,innerSpring,middle,innerCrown,.012);
     windowRib(middle,innerCrown,0,innerSpring,.012);
    }


   }
   // v0.79: Deep buttress towers between the lancet bays. The front and side
   // faces have actual depth; they are not merely colored wall overlays.
   // Solid-wall-only placement avoids portals, doors and collision topology.
   for(int boundary=0;boundary<=bayCount;++boundary){
    const double fraction=bayLayout.boundary(boundary);
    const sector::V foot=wall.a+edge*fraction;
    const double floor=r.floorAt(foot),top=r.ceil-.25;
    const double width=.23,projection=.48;
    const sector::V l=foot-along*width,rr=foot+along*width;
    const sector::V lf=l+inward*projection,rf=rr+inward*projection;
    // Front face and two deep returns create a readable buttress silhouette.
    // v2.23: stone face is lighter than the recessed returns.
    glColor3f(.335f,.335f,.32f);
    wallBatch.begin(GL_QUADS);v(lf,floor+.10);v(rf,floor+.10);v(rf,top-.58);v(lf,top-.58);
    glColor3f(.205f,.21f,.205f);
    wallBatch.begin(GL_QUADS);v(l,floor+.10);v(lf,floor+.10);v(lf,top-.58);v(l,top-.58);
    v(rf,floor+.10);v(rr,floor+.10);v(rr,top-.58);v(rf,top-.58);
    // v0.82: layered masonry plinth and capital wrap the buttress on three
    // visible sides. Distinct stone bands connect the shaft to the vault bay.
    // These are shallow decorative faces; the underlying wall is still solid.
    for(int band=0;band<3;++band){
     const double z=(band==0)?floor+.18:((band==1)?floor+.79:top-.92);
     const double height=(band==0)?.24:((band==1)?.12:.26);
     const double flare=(band==2)?.15:.10;
     const sector::V bl=l-along*flare+inward*(projection+.045);
     const sector::V br=rr+along*flare+inward*(projection+.045);
     glColor3f(band==2?.39f:.30f,band==2?.40f:.32f,band==2?.43f:.36f);
     wallBatch.begin(GL_QUADS);
     v(bl,z);v(br,z);v(br,z+height);v(bl,z+height);
     glColor3f(.12f,.16f,.21f);
     v(l-along*flare,z);v(bl,z);v(bl,z+height);v(l-along*flare,z+height);
     v(br,z);v(rr+along*flare,z);v(rr+along*flare,z+height);v(br,z+height);

    }
    // Vertical stone joints are set into the face, not floating in the room.
    glColor3f(.095f,.13f,.17f);
    // v2.24: repeated course bands with smaller intervals and more visible depth.
    for(int course=1;course<8;++course){
     const double z=floor+.90+(top-floor-2.0)*course/8.;
     wallBatch.begin(GL_QUADS);
     v(lf+inward*.009,z);v(rf+inward*.009,z);
     v(rf+inward*.009,z+.048);v(lf+inward*.009,z+.048);

    }
    // v1.13: stepped load-bearing-looking pilaster relief. The layered shaft
    // extends into the nave, so the springer reads as part of a massive pier
    // instead of a thin stripe painted on the wall. Decorative only: solid
    // walls retain their original collision topology and portal geometry.
    const double pierFront=projection+.13;
    const double shaftTop=std::max(floor+.65,top-1.18);
    for(int tier=0;tier<3;++tier){
     const double flare=(tier==0?.15:(tier==1?.095:.045));
     const double depth=pierFront+(tier==0?.15:(tier==1?.08:0.));
     const double low=(tier==0?floor+.04:(tier==1?floor+.54:floor+1.03));
     const double high=(tier==0?floor+.54:(tier==1?floor+1.03:shaftTop));
     if(high<=low)continue;
     const sector::V a=foot-along*(width+flare),b=foot+along*(width+flare);
     const sector::V af=a+inward*depth,bf=b+inward*depth;
     glColor3f(tier==2?.34f:.28f,tier==2?.36f:.30f,tier==2?.40f:.34f);
     wallBatch.begin(GL_QUADS);v(af,low);v(bf,low);v(bf,high);v(af,high);
     glColor3f(.13f,.17f,.22f);
     wallBatch.begin(GL_QUADS);
     v(a,low);v(af,low);v(af,high);v(a,high);
     v(bf,low);v(b,low);v(b,high);v(bf,high);

    }
    // Deep projecting capital physically bridges the shaft and its springers.
    const double capLow=shaftTop,capHigh=std::min(top-.48,shaftTop+.40);
    if(capHigh>capLow){
     const sector::V ca=foot-along*(width+.20),cb=foot+along*(width+.20);
     const sector::V caf=ca+inward*(pierFront+.21),cbf=cb+inward*(pierFront+.21);
     glColor3f(.43f,.44f,.46f);wallBatch.begin(GL_QUADS);
     v(caf,capLow);v(cbf,capLow);v(cbf,capHigh);v(caf,capHigh);
     glColor3f(.17f,.19f,.23f);
     v(ca,capLow);v(caf,capLow);v(caf,capHigh);v(ca,capHigh);
     v(cbf,capLow);v(cb,capLow);v(cb,capHigh);v(cbf,capHigh);

    }
    // v2.04: vault-bearing cap ties each buttress to its springline.
    // Bounded below the existing spring elevation; no crossing roof ribs.
    {
     const double bearing=cathedral::profile(r.ceil,floor).spring;
     const double capZ=std::min(top-.42,bearing-.28);
     const sector::V capBack=foot+inward*(projection-.07);
     const sector::V capFront=foot+inward*(projection+.13);
     glColor3f(.42f,.44f,.46f);
     wallBatch.begin(GL_QUADS);
     v(capBack-along*.27,capZ);v(capBack+along*.27,capZ);
     v(capFront+along*.27,capZ);v(capFront-along*.27,capZ);

     glColor3f(.19f,.23f,.29f);
     wallBatch.begin(GL_QUADS);
     v(capFront-along*.27,capZ-.11);v(capFront+along*.27,capZ-.11);
     v(capFront+along*.27,capZ);v(capFront-along*.27,capZ);

    }
    // v0.84: structural springer rising from each buttress toward the vault.
    // The two stone haunches meet at a pointed keystone below the canopy;
    // unlike the former crossing ribs they stay within the wall bay.
    // v0.91: Keep springers below the common vault springline. Previously
    // the tips rose above it, visually piercing the canopy in tall rooms.
    const double vaultSpringZ=cathedral::profile(r.ceil,floor).spring;
    const double springZ=std::min(top-.75,vaultSpringZ-.90);
    const double crownZ=std::min(vaultSpringZ-.10,springZ+.62);
    const double reach=std::min(1.0,length/bayCount*.19);
    const sector::V face=foot+inward*(projection+.015);
    for(int sign=-1;sign<=1;sign+=2){
     const sector::V outer=face+along*(sign*.10);
     const sector::V shoulderPt=face+along*(sign*reach)+inward*.08;
     glColor3f(.35f,.39f,.45f);
     wallBatch.begin(GL_QUADS);
     v(outer,springZ-.18);v(shoulderPt,crownZ-.10);
     v(shoulderPt+inward*.13,crownZ-.10);v(outer+inward*.13,springZ-.18);

     glColor3f(.14f,.19f,.25f);
     wallBatch.begin(GL_QUADS);
     v(outer,springZ-.18);v(shoulderPt,crownZ-.10);
     v(shoulderPt,crownZ+.025);v(outer,springZ-.035);

    }
    // Raised pointed crown and projecting capital, inset with warm/cool trim.
    glColor3f(.44f,.43f,.42f);
    wallBatch.begin(GL_TRIANGLES);v(lf,top-.58);v(rf,top-.58);
    v(foot+inward*projection,std::min(top+.04,vaultSpringZ-.08));
    glColor3f(.40f,.43f,.47f);
    wallBatch.begin(GL_QUADS);v(lf-along*.07,floor+.42);v(rf+along*.07,floor+.42);
    v(rf+along*.07,floor+.60);v(lf-along*.07,floor+.60);
    const bool cool=((theme>>(boundary%16))&1u)!=0;
    // v2.59.332: retire the unbroken cyan/orange neon strip running
    // from floor to roof. The buttress is load-bearing stone, not a lamp.
    // Keep a small recessed slate inset below its capital instead.
    const double insetLow=std::max(floor+1.25,top-1.85);
    const double insetHigh=top-1.12;
    if(insetHigh>insetLow+.12){
     glColor3f(cool?.10f:.19f,cool?.17f:.14f,cool?.21f:.11f);
     const sector::V gl=foot-along*.027+inward*(projection+.012);
     const sector::V gr=foot+along*.027+inward*(projection+.012);
     wallBatch.begin(GL_QUADS);v(gl,insetLow);v(gr,insetLow);
     v(gr,insetHigh);v(gl,insetHigh);
    }
   }
  }
  glEnable(GL_TEXTURE_2D);
 }
 // v0.67: Cathedral-only upper lancet windows and transverse vault crowns.
 // These sit on solid walls, above player height, and never modify collision.
 if((r.kind==72 || r.kind==73) && r.ceil-r.floor<8.0){
  glDisable(GL_TEXTURE_2D);
  for(size_t wi=0;wi<r.walls.size();++wi){
   const auto& wall=r.walls[wi];
   WallAuditScope wallOwner(static_cast<int>(index),static_cast<int>(wi),wall.neighbor,"cathedral_architecture");
   OrderedArchitectureBatch wallBatch;
   if(wall.neighbor>=0 || isDoorWall(index,wi,doors))continue;
   const sector::V delta=wall.b-wall.a;
   const double length=std::sqrt(sector::len2(delta));
   if(length<3.5)continue;
   const sector::V along=delta*(1./length), inward=roomFacingNormal(r,delta);
   const sector::V mid=(wall.a+wall.b)*.5;
   const double base=r.floorAt(mid),height=r.ceil-base;
   if(height<6.5)continue;
   const int count=std::max(1,std::min(4,int(length/2.6)));
   for(int k=0;k<count;++k){
    const sector::V center=wall.a+delta*((k+.5)/count);
    const double lower=base+height*.48, upper=base+height*.84;
    const sector::V l=center-along*.39+inward*.20;
    const sector::V rr=center+along*.39+inward*.20;
    // Dark inset, two-tone pointed lancet and luminous vertical tracery.
    glColor3f(.035f,.055f,.09f);
    wallBatch.begin(GL_QUADS);v(l,lower);v(rr,lower);v(rr,upper-.45);v(l,upper-.45);
    wallBatch.begin(GL_TRIANGLES);v(l,upper-.45);v(rr,upper-.45);v(center+inward*.20,upper);
    // v2.59.332: slate-colored inset, not a luminous vertical neon bar.
    glColor3f(.10f,.16f,.20f);
    const sector::V glowL=center-along*.055+inward*.225;
    const sector::V glowR=center+along*.055+inward*.225;
    wallBatch.begin(GL_QUADS);v(glowL,lower+.15);v(glowR,lower+.15);v(glowR,upper-.55);v(glowL,upper-.55);
    glColor3f(.42f,.43f,.43f);
    const sector::V frameL=l-along*.09+inward*.025;
    const sector::V frameR=rr+along*.09+inward*.025;
    wallBatch.begin(GL_QUADS);v(frameL,lower-.13);v(frameR,lower-.13);v(frameR,lower);v(frameL,lower);
    // Narrow jambs and a stone apex visually integrate the glass with its wall.
    for(int side=-1;side<=1;side+=2){
     const sector::V jamb=center+along*(side*.44)+inward*.24;
     wallBatch.begin(GL_QUADS);
     v(jamb-along*.055,lower);v(jamb+along*.055,lower);
     v(jamb+along*.055,upper-.43);v(jamb-along*.055,upper-.43);

    }
    wallBatch.begin(GL_TRIANGLES);
    v(center-along*.44+inward*.24,upper-.43);
    v(center+along*.44+inward*.24,upper-.43);
    v(center+inward*.24,upper+.08);
   }
  }
  glEnable(GL_TEXTURE_2D);
 }
// Capture-only vault-room attribution. Unset means all rooms render normally.
// This applies to both adaptive and four-sided vaulted roofs, not planar ceilings.
const char* vaultRoomFilter=std::getenv("RETRO_FPS_VAULT_ROOM");
const bool vaultRoomAllowed=!vaultRoomFilter || std::string(vaultRoomFilter)==std::to_string(index);
 // v2.34: Adaptive curved ceiling for irregular cathedral footprints.
 // Ear-clipped triangles keep the mesh inside concave room outlines; each
 // triangle is subdivided so the common curved heightfield is visible.
 if(roomUsesAdaptiveVault(r) && !(std::getenv("RETRO_FPS_ISOLATE_PASS") && std::strcmp(std::getenv("RETRO_FPS_ISOLATE_PASS"),"vault_roof")==0) && vaultRoomAllowed){
  PrimitivePassScope roofAudit("vault_roof_geometry");
  const int n=int(r.walls.size());
  std::vector<int> ids;ids.reserve(n);
  double minX=1e9,maxX=-1e9,minY=1e9,maxY=-1e9,area=0.;
  for(int i=0;i<n;++i){
   ids.push_back(i);const auto a=r.walls[i].a,b=r.walls[(i+1)%n].a;
   minX=std::min(minX,a.x);maxX=std::max(maxX,a.x);
   minY=std::min(minY,a.y);maxY=std::max(maxY,a.y);
   area+=sector::cross(a,b);
  }
  // Degenerate portal-split footprints must not divide by zero in the
  // adaptive vault heightfield. Clamp only the normalization denominators;
  // the original world-space vertices and portal geometry remain unchanged.
  const double sx=std::max(1e-5,maxX-minX),sy=std::max(1e-5,maxY-minY);
  double sgn=area>=0?1.:-1.;
  const auto vault=cathedral::profile(r.ceil,r.floor);
  const auto zAt=[&](sector::V p){
   const double u=2.*(p.x-minX)/sx-1.,vv=2.*(p.y-minY)/sy-1.;
   return vault.elevation(u,vv);
  };
  glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,art.basalt);
  const auto vertex=[&](sector::V p){
   // v2.70: Continuous vault relief shading, derived from the shared roof
   // heightfield rather than random per-triangle colors. This keeps adjacent
   // tessellation edges visually seamless and preserves texture ownership.
   const double u=2.*(p.x-minX)/sx-1.;
   const double w=2.*(p.y-minY)/sy-1.;
   const double edge=std::min(1.,std::max(std::abs(u),std::abs(w)));
   const float shade=float(.82-.19*edge);
   glColor3f(shade*.94f,shade*.90f,shade*.84f);
   glTexCoord2d(p.x*.55,p.y*.55);v(p,vault.elevation(u,w));
  };
  // v2.291: A failed procedural polygon must never emit NaN roof vertices,
  // reversed triangles or zero-area subdivisions. Count rejected candidates
  // so a missing ceiling can be traced to its actual room at capture time.
  unsigned rejectedRoofTriangles=0;
  unsigned acceptedRoofTriangles=0;
  // v2.295: share exactly one validation policy between preflight and
  // emission. A convex recovery must be all-or-nothing: partially emitted
  // roof fans can overlap subsequent geometry or leave misleading seams.
  const auto roofTriangleValid=[&](sector::V a,sector::V b,sector::V c){
   const double signedArea=sector::cross(b-a,c-a);
   return std::isfinite(a.x)&&std::isfinite(a.y)&&
          std::isfinite(b.x)&&std::isfinite(b.y)&&
          std::isfinite(c.x)&&std::isfinite(c.y)&&
          std::isfinite(signedArea)&&sgn*signedArea>1e-10&&
          std::isfinite(zAt(a))&&std::isfinite(zAt(b))&&std::isfinite(zAt(c));
  };
  // All accepted ears and recovery triangles share this room's texture,
  // diagnostic state and audit owner. Open lazily after validation, and close
  // before perimeter geometry can change primitive type or render state.
  const int vaultLodSteps=(vaultLodEnabled && nearestRoomDistance>40.)?3:6;
  bool roofBatchOpen=false;
  const auto subdivide=[&](sector::V a,sector::V b,sector::V c)->bool{
   if(!roofTriangleValid(a,b,c)){
    ++rejectedRoofTriangles;
    return false;
   }
   ++acceptedRoofTriangles;
   // Fixed 6x6 triangular lattice; matching heightfield on shared edges.
   constexpr int maxSteps=6;
   const int steps=vaultLodSteps;
   const auto ab=b-a,ac=c-a;
   const auto point=[&](int i,int j){
    return a+ab*(double(i)/steps)+ac*(double(j)/steps);
   };
   sector::V lattice[maxSteps+1][maxSteps+1];
   for(int i=0;i<=steps;++i)for(int j=0;j<=steps-i;++j)lattice[i][j]=point(i,j);
   if(!roofBatchOpen){auditedBegin(GL_TRIANGLES);roofBatchOpen=true;}
   for(int i=0;i<steps;++i)for(int j=0;j<steps-i;++j){
    const auto p00=lattice[i][j],p10=lattice[i+1][j],p01=lattice[i][j+1];
    vertex(p00);vertex(p10);vertex(p01);
    if(i+j+1<steps){
     vertex(p10);vertex(lattice[i+1][j+1]);vertex(p01);
    }
   }
   return true;
  };
  // v2.59.97: A generated sector can contain many collinear boundary
  // vertices (wall subdivisions and door cuts). They are not polygon corners.
  // Remove them from the *triangulation index list only*: this preserves the
  // original walls and portals while preventing zero-area ears from stalling
  // the adaptive roof and leaving an open ceiling.
  // v2.59.321: sanitize the polygon ring before ear clipping. Procedural
  // portal cuts can leave duplicate or microscopic boundary edges; these
  // otherwise strand an unrendered triangle even after the relaxed pass.
  // Only the roof index ring changes; collision and wall ownership do not.
  bool ringChanged=true;
  while(ringChanged && ids.size()>3){
   ringChanged=false;
   for(size_t k=0;k<ids.size();++k){
    const auto a=r.walls[ids[k]].a;
    const auto b=r.walls[ids[(k+1)%ids.size()]].a;
    if(sector::len2(b-a)<1e-10){
     ids.erase(ids.begin()+(k+1)%ids.size());
     ringChanged=true;break;
    }
   }
  }
  bool removed=true;
  while(removed && ids.size()>3){
   removed=false;
   for(size_t k=0;k<ids.size();++k){
    const auto a=r.walls[ids[(k+ids.size()-1)%ids.size()]].a;
    const auto b=r.walls[ids[k]].a;
    const auto c=r.walls[ids[(k+1)%ids.size()]].a;
    const double cross=sector::cross(b-a,c-b);
    const double scale=std::max(1.,std::sqrt(sector::len2(c-a)));
    if(std::abs(cross)<1e-8*scale && sector::dot(b-a,c-b)>=-1e-8){
     ids.erase(ids.begin()+k);removed=true;break;
    }
   }
  }
  // Re-evaluate winding from the sanitized ring. Duplicate and collinear
  // portal cuts can distort the original ring's signed-area calculation.
  // The ear clipper must use the orientation of the vertices it actually sees.
  double cleanArea=0.;
  for(size_t k=0;k<ids.size();++k){
   const auto a=r.walls[ids[k]].a;
   const auto b=r.walls[ids[(k+1)%ids.size()]].a;
   cleanArea+=sector::cross(a,b);
  }
  if(std::abs(cleanArea)>1e-10)sgn=cleanArea>0.?1.:-1.;
  // v2.290: The adaptive vault must apply the same diagonal containment
  // safeguards as planar floors. A triangle-inside test alone cannot
  // prevent a roof ear from crossing a concave boundary or a portal cut.
  const auto roofDiagonalValid=[&](int ia,int ic){
   const auto a=r.walls[ia].a,c=r.walls[ic].a;
   const auto edge=c-a;
   if(sector::len2(edge)<=1e-12)return false;
   const auto mid=(a+c)*.5;
   bool inside=false;
   for(size_t e=0;e<ids.size();++e){
    const int iu=ids[e],iv=ids[(e+1)%ids.size()];
    const auto u=r.walls[iu].a,w=r.walls[iv].a;
    if((u.y>mid.y)!=(w.y>mid.y)){
     const double x=u.x+(mid.y-u.y)*(w.x-u.x)/(w.y-u.y);
     if(mid.x<x)inside=!inside;
    }
    // Intersections with non-incident polygon edges are not valid ears.
    if(iu!=ia && iu!=ic && iv!=ia && iv!=ic){
     const double d1=sector::cross(edge,u-a),d2=sector::cross(edge,w-a);
     const double d3=sector::cross(w-u,a-u),d4=sector::cross(w-u,c-u);
     if(d1*d2< -1e-20 && d3*d4< -1e-20)return false;
    }
   }
   if(!inside)return false;
   for(int idx:ids){
    if(idx==ia||idx==ic)continue;
    const auto q=r.walls[idx].a;
    if(std::abs(sector::cross(edge,q-a))<1e-9 &&
       sector::dot(q-a,q-c)<=1e-9)return false;
   }
   return true;
  };
  int guard=0;
  while(ids.size()>3 && guard++<n*n){
   bool clipped=false;
   for(size_t k=0;k<ids.size();++k){
    const int ia=ids[(k+ids.size()-1)%ids.size()],ib=ids[k],ic=ids[(k+1)%ids.size()];
    const auto a=r.walls[ia].a,b=r.walls[ib].a,c=r.walls[ic].a;
    if(sgn*sector::cross(b-a,c-b)<=1e-9)continue;
    bool contains=false;
    for(int idx:ids){if(idx==ia||idx==ib||idx==ic)continue;
     const auto p=r.walls[idx].a;
     if(sgn*sector::cross(b-a,p-a)>1e-9 &&
        sgn*sector::cross(c-b,p-b)>1e-9 &&
        sgn*sector::cross(a-c,p-c)>1e-9){contains=true;break;}
    }
    if(contains || !roofDiagonalValid(ia,ic))continue;
    if(!subdivide(a,b,c))continue;
    ids.erase(ids.begin()+k);clipped=true;break;
   }
   if(!clipped)break;
  }
  // v2.59.320: An ear-clipping stall used to silently abandon the
  // remaining polygon, leaving a real triangular opening in the vault.
  // First try a relaxed, visibility-checked ear on the remaining ring.
  // Do not fan-fill concave polygons: that would create floating slabs.
  while(ids.size()>3){
   bool clipped=false;
   for(size_t k=0;k<ids.size();++k){
    const int ia=ids[(k+ids.size()-1)%ids.size()];
    const int ib=ids[k];
    const int ic=ids[(k+1)%ids.size()];
    const auto a=r.walls[ia].a,b=r.walls[ib].a,c=r.walls[ic].a;
    const double signedArea=sgn*sector::cross(b-a,c-b);
    if(signedArea<=1e-11)continue;
    bool obstructed=false;
    for(int idx:ids){
     if(idx==ia||idx==ib||idx==ic)continue;
     const auto q=r.walls[idx].a;
     // Points on the diagonal count as obstructions unless they are
     // coincident with an endpoint. This prevents invalid concave ears.
     const double ab=sgn*sector::cross(b-a,q-a);
     const double bc=sgn*sector::cross(c-b,q-b);
     const double ca=sgn*sector::cross(a-c,q-c);
     if(ab>=-1e-10&&bc>=-1e-10&&ca>=-1e-10 &&
        sector::len2(q-a)>1e-12&&sector::len2(q-c)>1e-12){obstructed=true;break;}
    }
    if(obstructed || !roofDiagonalValid(ia,ic))continue;
    if(!subdivide(a,b,c))continue;
    ids.erase(ids.begin()+k);clipped=true;break;
   }
   if(!clipped)break; // Leave genuinely invalid topology unfilled, never guess.
  }
  // v2.284: A stalled ear clipper can leave a ceiling opening even when
  // the remaining ring is strictly convex. Only in that provably safe case,
  // triangulate the remaining ring as a fan. Never fan-fill a concave ring:
  // that could place stone slabs outside the actual room footprint.
  if(ids.size()>3){
   bool convexRemainder=true;
   for(size_t k=0;k<ids.size();++k){
    const auto a=r.walls[ids[(k+ids.size()-1)%ids.size()]].a;
    const auto b=r.walls[ids[k]].a;
    const auto c=r.walls[ids[(k+1)%ids.size()]].a;
    if(!std::isfinite(a.x)||!std::isfinite(a.y)||
       !std::isfinite(b.x)||!std::isfinite(b.y)||
       !std::isfinite(c.x)||!std::isfinite(c.y)||
       sgn*sector::cross(b-a,c-b)<=1e-10){convexRemainder=false;break;}
   }
   // v2.285: A consistent turning direction alone is insufficient for
   // a safe fan: self-intersecting (star) rings can have uniform turns.
   // Reject any crossing of non-adjacent remaining boundary segments.
   if(convexRemainder){
    for(size_t i=0;i<ids.size() && convexRemainder;++i){
     const auto a=r.walls[ids[i]].a;
     const auto b=r.walls[ids[(i+1)%ids.size()]].a;
     for(size_t j=i+1;j<ids.size();++j){
      if(j==i+1 || (i==0 && j+1==ids.size()))continue;
      const auto c=r.walls[ids[j]].a;
      const auto d=r.walls[ids[(j+1)%ids.size()]].a;
      const double abC=sector::cross(b-a,c-a);
      const double abD=sector::cross(b-a,d-a);
      const double cdA=sector::cross(d-c,a-c);
      const double cdB=sector::cross(d-c,b-c);
      if(abC*abD<0.0 && cdA*cdB<0.0){convexRemainder=false;break;}
     }
    }
   }
   if(convexRemainder){
    const auto anchor=r.walls[ids.front()].a;
    // Validate the entire fan BEFORE any GL submissions. If one triangle
    // fails, do not leave a half-filled roof behind.
    bool recoveryComplete=true;
    for(size_t k=1;k+1<ids.size();++k){
     if(!roofTriangleValid(anchor,r.walls[ids[k]].a,r.walls[ids[k+1]].a)){
      ++rejectedRoofTriangles;
      std::fprintf(stderr,"ADAPTIVE_VAULT_RECOVERY_REJECTED: room=%zu triangle=%zu reason=preflight\n",index,k);
      recoveryComplete=false;break;
     }
    }
    if(recoveryComplete){
     const size_t fanTriangles=ids.size()-2;
     for(size_t k=1;k+1<ids.size();++k)
      subdivide(anchor,r.walls[ids[k]].a,r.walls[ids[k+1]].a);
     std::fprintf(stderr,"ADAPTIVE_VAULT_CONVEX_RECOVERY: room=%zu triangles=%zu status=complete\n",index,fanTriangles);
     ids.clear();
    }else{
     std::fprintf(stderr,"ADAPTIVE_VAULT_UNFILLED: room=%zu remaining_vertices=%zu reason=fan_preflight\n",index,ids.size());
    }
   }else{
    std::fprintf(stderr,"ADAPTIVE_VAULT_UNFILLED: room=%zu remaining_vertices=%zu\n",index,ids.size());
   }
  }
  if(ids.size()==3){
   const auto a=r.walls[ids[0]].a,b=r.walls[ids[1]].a,c=r.walls[ids[2]].a;
   // The last ear is not exempt from winding/finite-height validation.
   if(!subdivide(a,b,c))
    std::fprintf(stderr,"ADAPTIVE_VAULT_FINAL_TRIANGLE_REJECTED: room=%zu\n",index);
  }
  if(roofBatchOpen)auditedEnd();
  if(rejectedRoofTriangles || ids.size()>3 || acceptedRoofTriangles==0){
   std::fprintf(stderr,
    "ADAPTIVE_VAULT_TRIANGLE_AUDIT: room=%zu accepted=%u rejected=%u remaining=%zu\n",
    index,acceptedRoofTriangles,rejectedRoofTriangles,ids.size());
  }
  // v2.59.322: Profile-following adaptive-vault perimeter closure.
  // Unlike the old solid-wall-only skirt, this includes the masonry ABOVE
  // portal lintels, but never enters the walkable opening. The same zAt()
  // function used by the roof tessellation determines the upper vertices.
  // A slight overlap into the roof avoids precision cracks at the seam.
  // Every segment is confined to its original sector boundary, preventing
  // detached horizontal slabs across concave rooms.
  unsigned adaptiveSeamPatches=0;
  // PORTAL_HEADER_BAND_CLOSED is superseded by PORTAL_ROOF_COVERAGE.
  unsigned portalHeaderBands=0;
  unsigned fullHeightPortalEdges=0;
  unsigned clippedPortalRoofSegments=0;
  const double spring=vault.spring;
  for(const auto& boundary:r.walls){
   const bool portal=boundary.neighbor>=0;
   // v2.310: A portal without a real lintel is full-height. Never
   // synthesize a horizontal masonry skirt across that opening. Reject
   // invalid lintels as well, before any OpenGL state is modified.
   if(portal && (!std::isfinite(boundary.lintel) || boundary.lintel<=0.0)){
    // v2.361: Require a unique reciprocal physical portal before placing
    // roof-following trim on a full-height passage.
    bool physicalFullHeightPortal=false;
    size_t reciprocalCount=0;
    if(static_cast<size_t>(boundary.neighbor)<world.rooms.size()){
     const auto& neighborRoom=world.rooms[boundary.neighbor];
     const auto coincident=[](sector::V a,sector::V b){
      return std::isfinite(a.x)&&std::isfinite(a.y)&&
             std::isfinite(b.x)&&std::isfinite(b.y)&&
             sector::len2(a-b)<=.04*.04;
     };
     for(const auto& back:neighborRoom.walls){
      if(back.neighbor!=static_cast<int>(index))continue;
      if(!((coincident(boundary.a,back.a)&&coincident(boundary.b,back.b))||
           (coincident(boundary.a,back.b)&&coincident(boundary.b,back.a))))continue;
      ++reciprocalCount;
      physicalFullHeightPortal=std::isfinite(boundary.sill)&&
       std::isfinite(back.sill)&&std::isfinite(back.lintel)&&
       std::abs(boundary.sill-back.sill)<=.04 && back.lintel<=0.0;
     }
    }
    if(reciprocalCount!=1 || !physicalFullHeightPortal){
     std::fprintf(stderr,
      "ADAPTIVE_VAULT_FULL_HEIGHT_TRIM_REJECTED: room=%zu neighbor=%d matches=%zu\n",
      index,boundary.neighbor,reciprocalCount);
     continue;
    }
    // v2.362: Clearance must be safe from BOTH connected rooms. A raised
    // neighboring floor could previously intersect roof fascia or jambs.
    const auto& adjoiningPortalRoom=world.rooms[boundary.neighbor];
    ++fullHeightPortalEdges;
    // v2.317: full-height portals are deliberately open all the way to
    // their vaulted roof. The old path skipped the whole boundary, leaving
    // the visible curved roof edge unframed. Add a narrow roof-side stone
    // reveal ABOVE the actual profile; never bridge or lower the opening.
    // This is a trim, not a fabricated lintel or opaque wall cap.
    const auto edge=boundary.b-boundary.a;
    const double edgeLen=std::sqrt(sector::len2(edge));
    if(!std::isfinite(edgeLen)||edgeLen<1e-5)continue;
    const int count=std::clamp(int(std::ceil(edgeLen*8.0)),16,96);
    glBindTexture(GL_TEXTURE_2D,art.basalt);
    glColor3f(.36f,.38f,.42f);
    { // One ordered run; close before the springer texture bindings below.
     OrderedArchitectureBatch trimBatch;
     for(int k=0;k<count;++k){
      const double t0=double(k)/count,t1=double(k+1)/count;
      const auto p0=boundary.a+edge*t0,p1=boundary.a+edge*t1;
      // v2.318: articulated arch voussoirs rather than a single flat strip.
      // Each block follows the real curved roof profile, with alternating
      // courses, narrow visible mortar joints and a taller central keystone.
      // The geometry remains entirely above zAt, preserving the aperture.
      const double centre=(t0+t1)*.5;
      const bool keystone=std::abs(centre-.5)<1.0/count;
      const double trim=keystone?.19:((k&1)?.115:.145);
      const double joint=std::min(.012,edgeLen/double(count)*.16);
      const double inset=joint/edgeLen;
      const auto q0=boundary.a+edge*(t0+inset);
      const auto q1=boundary.a+edge*(t1-inset);
      const double z0=zAt(q0),z1=zAt(q1);
      if(!std::isfinite(z0)||!std::isfinite(z1))continue;
      glColor3f(keystone?.57f:((k&1)?.39f:.47f),
                keystone?.55f:((k&1)?.40f:.46f),
                keystone?.52f:((k&1)?.44f:.49f));
      trimBatch.begin(GL_QUADS);
      glTexCoord2d(t0*edgeLen*.5,z0*.5);v(q0,z0);
      glTexCoord2d(t1*edgeLen*.5,z1*.5);v(q1,z1);
      glTexCoord2d(t1*edgeLen*.5,(z1+trim)*.5);v(q1,z1+trim);
      glTexCoord2d(t0*edgeLen*.5,(z0+trim)*.5);v(q0,z0+trim);
      // v2.319: the earlier voussoirs sat wholly ABOVE the vault roof and
      // could be occluded from the player's room. Add a thin underside
      // fascia following the same profile. Clamp each end to the actual
      // sloped floor plus 2.35 m so it cannot create a low doorway slab.
      // Emit only if BOTH endpoints have clearance; do not extrapolate
      // a rectangular lintel across a full-height opening.
      const double clearance=2.35;
      const double floor0=std::max(r.floorAt(q0),adjoiningPortalRoom.floorAt(q0));
      const double floor1=std::max(r.floorAt(q1),adjoiningPortalRoom.floorAt(q1));
      const double fascia0=std::min(.11,std::max(0.0,z0-floor0-clearance));
      const double fascia1=std::min(.11,std::max(0.0,z1-floor1-clearance));
      if(std::isfinite(floor0)&&std::isfinite(floor1)&&
         fascia0>.02&&fascia1>.02){
       glColor3f(keystone?.43f:((k&1)?.31f:.37f),
                 keystone?.42f:((k&1)?.33f:.37f),
                 keystone?.40f:((k&1)?.37f:.40f));
       trimBatch.begin(GL_QUADS);
       glTexCoord2d(t0*edgeLen*.5,(z0-fascia0)*.5);v(q0,z0-fascia0);
       glTexCoord2d(t1*edgeLen*.5,(z1-fascia1)*.5);v(q1,z1-fascia1);
       glTexCoord2d(t1*edgeLen*.5,z1*.5);v(q1,z1);
       glTexCoord2d(t0*edgeLen*.5,z0*.5);v(q0,z0);
      }
      ++adaptiveSeamPatches;
     }
    }
    // v2.320: Short, roof-following springer stones at BOTH jambs.
    // Unlike a lintel, these never span the opening. A per-endpoint floor
    // check avoids placing a stone where it would obstruct headroom.
    // Subdivide each bracket to track the same curved roof as the vault.
    OrderedArchitectureBatch portalBatch;
    bool basaltBound=false;
    const auto bindPortalStone=[&](){
     if(referenceDraw || !basaltBound){
      glBindTexture(GL_TEXTURE_2D,art.basalt);
      basaltBound=true;
     }
    };
    for(int side=0;side<2;++side){
     const double start=side==0?0.0:1.0;
     const double direction=side==0?1.0:-1.0;
     const double bracketSpan=std::min(.38,edgeLen*.12);
     if(bracketSpan<=.04)continue;
     const int bracketSteps=6;
     bindPortalStone();
     glColor3f(.47f,.45f,.43f);
     for(int k=0;k<bracketSteps;++k){
      const double d0=bracketSpan*double(k)/bracketSteps;
      const double d1=bracketSpan*double(k+1)/bracketSteps;
      // v2.321: mortar joints between springer blocks; sample the actual
      // endpoints after inset, so the roof and floor checks match what is
      // submitted to OpenGL. Keep the first and last stones anchored.
      const double mortar=std::min(.009,bracketSpan/double(bracketSteps)*.12);
      const double insetA=k==0?0.0:mortar;
      const double insetB=k==bracketSteps-1?0.0:mortar;
      const double sampleA=d0+insetA;
      const double sampleB=d1-insetB;
      if(sampleB<=sampleA)continue;
      const auto a=boundary.a+edge*(start+direction*sampleA/edgeLen);
      const auto b=boundary.a+edge*(start+direction*sampleB/edgeLen);
      const double roofA=zAt(a),roofB=zAt(b);
      const double floorA=std::max(r.floorAt(a),adjoiningPortalRoom.floorAt(a));
      const double floorB=std::max(r.floorAt(b),adjoiningPortalRoom.floorAt(b));
      if(!std::isfinite(roofA)||!std::isfinite(roofB)||
         !std::isfinite(floorA)||!std::isfinite(floorB))continue;
      // Taper into the opening rather than building a full-width cap.
      const double depthA=.30*(1.0-sampleA/bracketSpan);
      const double depthB=.30*(1.0-sampleB/bracketSpan);
      if(roofA-depthA<floorA+2.35 || roofB-depthB<floorB+2.35)continue;
      // Alternating block faces and a subtly brighter heel stone make the
      // support read as built masonry rather than one continuous slab.
      const float tone=(k==0?.53f:((k&1)?.39f:.46f));
      glColor3f(tone,tone*.96f,tone*.91f);
     if(referenceDraw)auditedBegin(GL_QUADS);else portalBatch.begin(GL_QUADS);
      glTexCoord2d(sampleA*.6,(roofA-depthA)*.5);v(a,roofA-depthA);
      glTexCoord2d(sampleB*.6,(roofB-depthB)*.5);v(b,roofB-depthB);
      glTexCoord2d(sampleB*.6,roofB*.5);v(b,roofB);
      glTexCoord2d(sampleA*.6,roofA*.5);v(a,roofA);
     if(referenceDraw)auditedEnd();
      ++adaptiveSeamPatches;
     }
    }
    // v2.322: The arch needs load-bearing side jambs, not just small
    // voussoirs floating along the roof. These are narrow, vertical
    // masonry courses at the TWO ends of a full-height opening. They
    // cannot create a horizontal slab over the walkable aperture.
    for(int side=0;side<2;++side){
     const double t0=side==0?0.0:1.0;
     const double t1=side==0?std::min(.105/edgeLen,.12):
                              1.0-std::min(.105/edgeLen,.12);
     const auto jambA=boundary.a+edge*t0;
     const auto jambB=boundary.a+edge*t1;
     const double floorA=std::max(r.floorAt(jambA),adjoiningPortalRoom.floorAt(jambA));
     const double floorB=std::max(r.floorAt(jambB),adjoiningPortalRoom.floorAt(jambB));
     const double roofA=zAt(jambA),roofB=zAt(jambB);
     if(!std::isfinite(floorA)||!std::isfinite(floorB)||
        !std::isfinite(roofA)||!std::isfinite(roofB))continue;
     const double base=std::max(floorA,floorB)+.035;
     const double top=std::min(roofA,roofB)-.12;
     if(top-base<2.35)continue;
     const int courses=std::clamp(int(std::ceil((top-base)/.39)),6,24);
     bindPortalStone();
     for(int course=0;course<courses;++course){
      const double joint=.014;
      const double lo=base+(top-base)*double(course)/courses+joint*.5;
      const double hi=base+(top-base)*double(course+1)/courses-joint*.5;
      if(hi<=lo)continue;
      const float tone=((course+side)&1)?.43f:.52f;
      glColor3f(tone,tone*.96f,tone*.91f);
     if(referenceDraw)auditedBegin(GL_QUADS);else portalBatch.begin(GL_QUADS);
      glTexCoord2d(0.0,lo*.5);v(jambA,lo);
      glTexCoord2d(.12,lo*.5);v(jambB,lo);
      glTexCoord2d(.12,hi*.5);v(jambB,hi);
      glTexCoord2d(0.0,hi*.5);v(jambA,hi);
     if(referenceDraw)auditedEnd();
      ++adaptiveSeamPatches;
     }
    }
    continue;
   }
   // v2.88: adaptive roof skirts use the same density policy as portal
   // seams, but reject non-finite/zero-length boundaries before casting.
   const sector::V boundaryEdge=boundary.b-boundary.a;
   const double boundaryLength=std::sqrt(sector::len2(boundaryEdge));
   if(!std::isfinite(boundaryLength) || boundaryLength<=1e-6)continue;
   const int edgeSegments=std::clamp(static_cast<int>(std::ceil(std::min(boundaryLength,12.0)*8.0)),16,96);
    OrderedArchitectureBatch portalBatch;
    bool basaltBound=false;
    const auto bindPortalStone=[&](){
     if(referenceDraw || !basaltBound){
      glBindTexture(GL_TEXTURE_2D,art.basalt);
      basaltBound=true;
     }
    };
   for(int j=0;j<edgeSegments;++j){
    const auto a=boundary.a+boundaryEdge*(double(j)/edgeSegments);
    const auto b=boundary.a+boundaryEdge*(double(j+1)/edgeSegments);
    const double za=zAt(a),zb=zAt(b);
    if(!std::isfinite(za)||!std::isfinite(zb))continue;
    // A portal's lower edge must stay above the real lintel. A solid
    // wall may begin at the vault springline. Both cases meet the same roof.
    // v2.315: The portal lintel, not the roof springline, is the bottom
    // of the wall above a doorway. When spring > lintel the old max()
    // omitted the entire band between them, creating a large rectangular
    // hole above the opening even though both roof and wall existed.
    // Full-height and invalid portals were rejected above.
    const double lower=portal?boundary.lintel:spring;
    if(!std::isfinite(lower))continue;
    // v2.188: the bottom of a portal roof skirt must NEVER descend
    // below its lintel, even when the curved roof dips beneath it.
    // Solid walls still meet the springline without creating a new door cap.
    // v2.308: Clip a portal roof skirt to the point where the curved
    // vault actually rises above the lintel. The old all-or-nothing
    // rejection dropped the *entire* segment if either endpoint dipped
    // below the lintel, leaving a visible wedge at the wall/roof junction.
    // The clipped skirt never enters the traversable doorway aperture.
    sector::V skirtA=a,skirtB=b;
    double topA=za,topB=zb;
    constexpr double skirtMinHeight=.025;
    if(portal){
     const double clipHeight=lower+skirtMinHeight;
     if(topA<=clipHeight && topB<=clipHeight){++clippedPortalRoofSegments;continue;}
     if(topA<clipHeight || topB<clipHeight){
      // v2.309: zAt is a curved vault profile, not a linear interpolation.
      // A chord intersection can leave the clipped endpoint below the
      // lintel, producing the very portal wedge this skirt should close.
      // Bisect the actual profile and keep the accepted side above the
      // clearance plane. Only one endpoint is below the plane here.
      const bool firstBelow=topA<clipHeight;
      double outside=firstBelow?0.0:1.0;
      double inside=firstBelow?1.0:0.0;
      bool validCut=true;
      for(int iteration=0;iteration<20;++iteration){
       const double midpoint=(outside+inside)*.5;
       const auto point=a+(b-a)*midpoint;
       const double height=zAt(point);
       if(!std::isfinite(height)){validCut=false;break;}
       if(height<clipHeight)outside=midpoint;
       else inside=midpoint;
      }
      if(!validCut){++clippedPortalRoofSegments;continue;}
      const auto cut=a+(b-a)*inside;
      const double cutHeight=zAt(cut);
      if(!std::isfinite(cutHeight)||cutHeight<clipHeight-1e-7){++clippedPortalRoofSegments;continue;}
      if(firstBelow){skirtA=cut;topA=cutHeight;}
      else {skirtB=cut;topB=cutHeight;}
     }
    }
    // v2.310: On portal boundaries the skirt must not extend below the
    // real lintel, including the texture-overlap epsilon used for solid walls.
    const double lowA=portal?lower:std::min(topA,lower)-cathedral::solidSeamOverlap;
    const double lowB=portal?lower:std::min(topB,lower)-cathedral::solidSeamOverlap;
    if(!std::isfinite(lower)||!std::isfinite(lowA)||!std::isfinite(lowB))continue;
    if(std::max(topA-lowA,topB-lowB)<skirtMinHeight)continue;
    if(sector::len2(skirtB-skirtA)<1e-12)continue;
    // Maintain world-space UV continuity after clipping the edge.
    const double uv0=std::sqrt(sector::len2(skirtA-boundary.a))*.5;
    const double uv1=std::sqrt(sector::len2(skirtB-boundary.a))*.5;
     bindPortalStone();
    glColor3f(.48f,.49f,.52f);
     if(referenceDraw)auditedBegin(GL_QUADS);else portalBatch.begin(GL_QUADS);
    glTexCoord2d(uv0,lowA*.5);v(skirtA,lowA);glTexCoord2d(uv1,lowB*.5);v(skirtB,lowB);
    glTexCoord2d(uv1,(topB+.025)*.5);v(skirtB,topB+.025);glTexCoord2d(uv0,(topA+.025)*.5);v(skirtA,topA+.025);
     if(referenceDraw)auditedEnd();
    if(portal){
     glColor3f(.43f,.44f,.47f);
     if(referenceDraw)auditedBegin(GL_QUADS);else portalBatch.begin(GL_QUADS);
     glTexCoord2d(uv0,(topA+.025)*.5);v(skirtA,topA+.025);glTexCoord2d(uv1,(topB+.025)*.5);v(skirtB,topB+.025);
     glTexCoord2d(uv1,lowB*.5);v(skirtB,lowB);glTexCoord2d(uv0,lowA*.5);v(skirtA,lowA);
     if(referenceDraw)auditedEnd();
    }
    ++adaptiveSeamPatches;
    if(portal && spring>boundary.lintel+.025)++portalHeaderBands;
   }
  }
  if(verbosePortalAudit() && (portalHeaderBands || fullHeightPortalEdges || clippedPortalRoofSegments))
   std::fprintf(stderr,
    "PORTAL_ROOF_COVERAGE: room=%zu header_patches=%u full_height_edges=%u clipped_segments=%u\n",
    index,portalHeaderBands,fullHeightPortalEdges,clippedPortalRoofSegments);
  // v2.59.326: connect the *two actual curved roof profiles* across a
  // reciprocal indoor portal. A single-room skirt cannot close a wedge when
  // the neighboring room has a different vault springline or ceiling height.
  // Submit once per pair; the lowest vertex never enters the portal aperture.
  unsigned sharedVaultJoints=0;
  // Diagnostic counters classify WHY roof boundaries remain open.
  // These count actual boundary decisions, not successful pixels.
  unsigned vaultNonreciprocal=0, vaultUnpaired=0;
  unsigned vaultFullHeightEdges=0, vaultMismatchedSegments=0;
  unsigned vaultLowClearanceSegments=0, vaultMatchingSeams=0;
  unsigned vaultDifferingRoofEdges=0, vaultThinJointSegments=0;
  unsigned vaultUpperWallPatches=0;
  for(const auto& boundary:r.walls){
   const int neighborId=boundary.neighbor;
   if(neighborId<0 || size_t(neighborId)>=world.rooms.size())continue;
   const auto& adjacent=world.rooms[size_t(neighborId)];
   // v2.338: Shared-vault seams are owned by the lower room ID, but
   // mixed-roof upper walls belong to the vaulted room even when its ID
   // is higher than the neighboring flat-roof room. Previously the
   // unconditional index ordering silently skipped those connections.
   const bool adjacentVaulted=roomHasVaultCanopy(adjacent)||roomUsesAdaptiveVault(adjacent);
   if(index>=size_t(neighborId) && adjacentVaulted)continue;
   // v2.89: never bridge two roofs unless the opposite sector owns the
   // same physical edge. A stale neighbor index could draw a detached cap.
   const auto edge=boundary.b-boundary.a;
   const double edgeLength=std::sqrt(sector::len2(edge));
   if(!std::isfinite(edgeLength)||edgeLength<=1e-6)continue;
   bool reciprocal=false;
   for(const auto& opposite:adjacent.walls){
    if(opposite.neighbor!=static_cast<int>(index))continue;
    const auto endpointsClose=[](sector::V a,sector::V b){
     return std::isfinite(a.x)&&std::isfinite(a.y)&&
            std::isfinite(b.x)&&std::isfinite(b.y)&&
            sector::len2(a-b)<=.04*.04;
    };
    if((endpointsClose(boundary.a,opposite.a)&&endpointsClose(boundary.b,opposite.b))||
       (endpointsClose(boundary.a,opposite.b)&&endpointsClose(boundary.b,opposite.a))){
     reciprocal=true;break;
    }
   }
   if(!reciprocal){
    ++vaultNonreciprocal;
    std::fprintf(stderr,
     "VAULT_NONRECIPROCAL_EDGE: room=%zu neighbor=%d length=%.3f "
     "full_height=%d\n",index,neighborId,edgeLength,
     boundary.lintel<=0.0?1:0);
    continue;
   }
   if(r.outdoor || adjacent.outdoor ||
      !adjacentVaulted){
    // v2.333: do not conflate a legitimate outdoor boundary with a
    // missing neighboring vault. The latter can explain an upper gap.
    const bool outdoorPair=r.outdoor||adjacent.outdoor;
    if(!outdoorPair)++vaultUnpaired;
    // v2.334: a vaulted room can join a conventional indoor Gothic room.
    // The old shared-vault path discarded this edge entirely. Bridge only
    // the UPPER WALL between the sampled vault profile and the neighboring
    // flat ceiling, and only when both rooms have safe passage headroom.
    // Never invent a lintel across a full-height opening.
    unsigned mixedRoofPatches=0;
    unsigned mixedRoofClearanceRejected=0;
    unsigned mixedRoofCrossingRejected=0;
    // v2.339: track actual submitted vertical span and material/render state.
    // Patch counts alone could not distinguish correct enclosure from geometry
    // rendered at the wrong elevation or without a bound texture.
    double mixedRoofMinZ=std::numeric_limits<double>::infinity();
    double mixedRoofMaxZ=-std::numeric_limits<double>::infinity();
    unsigned mixedRoofDepthDisabled=0;
    unsigned mixedRoofTextureDisabled=0;
    unsigned mixedRoofDepthWriteDisabled=0;
    unsigned mixedRoofCullingEnabled=0;
    // The captured rooms 27->29 and 39->41 have no matching vault,
    // but v2.334 produced no MIXED_ROOF_UPPER_WALL record: the extra
    // Gothic-kind restriction excluded otherwise valid indoor neighbors.
    // Roof ownership and reciprocal connectivity are the correct
    // structural requirements; material styling must not determine
    // whether an upper wall is constructed.
    const bool mixedRoofEligible=!outdoorPair && boundary.lintel<=0.0 &&
       std::isfinite(adjacent.ceil);
    if(mixedRoofEligible){
     const int steps=std::clamp(int(std::ceil(edgeLength*6.0)),16,96);
     GLboolean textureWasEnabled=0,depthWasEnabled=0,cullingWasEnabled=0,depthWriteWasEnabled=0;
     bool mixedOpen=false;
     auto restoreMixed=[&](){
       if(!depthWriteWasEnabled)glDepthMask(GL_FALSE);
       if(cullingWasEnabled)glEnable(GL_CULL_FACE);
       if(!depthWasEnabled)glDisable(GL_DEPTH_TEST);
       if(!textureWasEnabled)glDisable(GL_TEXTURE_2D);
     };
     for(int k=0;k<steps;++k){
      const auto a=boundary.a+edge*(double(k)/steps);
      const auto b=boundary.a+edge*(double(k+1)/steps);
      const auto middle=(a+b)*.5;
      const double roofA=zAt(a),roofB=zAt(b),roofMid=zAt(middle);
      const double flat=adjacent.ceil;
      const double floorA=std::max(r.floorAt(a),adjacent.floorAt(a));
      const double floorB=std::max(r.floorAt(b),adjacent.floorAt(b));
      const double floorMid=std::max(r.floorAt(middle),adjacent.floorAt(middle));
      if(!std::isfinite(roofA)||!std::isfinite(roofB)||
         !std::isfinite(roofMid)||!std::isfinite(floorA)||
         !std::isfinite(floorB)||!std::isfinite(floorMid))continue;
      const double lowA=std::min(roofA,flat),lowB=std::min(roofB,flat);
      const double highA=std::max(roofA,flat),highB=std::max(roofB,flat);
      // Clearance belongs to each split piece, not to the unsplit
      // crossing interval: one rejected end must not discard the other
      // valid half of a curved/flat ceiling transition.
      if(std::max(highA-lowA,highB-lowB)<.025)continue;
      // v2.336: Crossing a flat ceiling is not a reason to leave a
      // missing wall slice. Find the crossing on the sampled vault,
      // then render each nonzero portion on its own side.
      sector::V endpoints[3]={a,b,b};
      int pieces=1;
      if((roofA-flat)*(roofB-flat)<0.0){
       double lo=0.0,hi=1.0;
       const bool startsAbove=roofA>flat;
       bool validCrossing=true;
       for(int iteration=0;iteration<22;++iteration){
        const double t=(lo+hi)*.5;
        const auto point=a+(b-a)*t;
        const double height=zAt(point);
        if(!std::isfinite(height)){validCrossing=false;break;}
        if((height>flat)==startsAbove)lo=t;
        else hi=t;
       }
       const auto crossing=a+(b-a)*((lo+hi)*.5);
       if(!validCrossing||!std::isfinite(crossing.x)||!std::isfinite(crossing.y)){
        ++mixedRoofCrossingRejected;continue;
       }
       endpoints[1]=crossing;
       pieces=2;
      }
      for(int piece=0;piece<pieces;++piece){
       const auto q0=piece==0?endpoints[0]:endpoints[1];
       const auto q1=piece==0?endpoints[1]:endpoints[2];
       const double h0=zAt(q0),h1=zAt(q1);
       if(!std::isfinite(h0)||!std::isfinite(h1))continue;
       double bottom0=std::min(h0,flat),bottom1=std::min(h1,flat);
       double top0=std::max(h0,flat),top1=std::max(h1,flat);
       const auto mid=(q0+q1)*.5;
       const double midHeight=zAt(mid);
       const double midFloor=std::max(r.floorAt(mid),adjacent.floorAt(mid));
       const double pieceFloor0=std::max(r.floorAt(q0),adjacent.floorAt(q0));
       const double pieceFloor1=std::max(r.floorAt(q1),adjacent.floorAt(q1));
       if(!std::isfinite(midHeight)||!std::isfinite(midFloor)||
          !std::isfinite(pieceFloor0)||!std::isfinite(pieceFloor1)||
          bottom0-pieceFloor0<2.35||bottom1-pieceFloor1<2.35||
          std::min(midHeight,flat)-midFloor<2.35){
        ++mixedRoofClearanceRejected;continue;
       }
       if(std::max(top0-bottom0,top1-bottom1)<.002)continue;
       // These gallery transitions bypass the later portal spandrel pass.
       // Fit their chords too: endpoint contact alone leaves curved slits.
       cathedral::SeamFit fit;
       bool sealed=true;
       for(int sample=0;sample<=16;++sample){
        const double t=double(sample)/16;
        const double roof=zAt(q0+(q1-q0)*t);
        if(!fit.include(t,std::min(roof,flat),std::max(roof,flat),
                        bottom0,bottom1,top0,top1)){sealed=false;break;}
       }
       if(!sealed){++mixedRoofClearanceRejected;continue;}
       bottom0=std::max(pieceFloor0+2.35,bottom0-fit.lowerDrop);
       bottom1=std::max(pieceFloor1+2.35,bottom1-fit.lowerDrop);
       top0+=fit.upperLift;top1+=fit.upperLift;
       for(int sample=0;sample<=32;++sample){
        const double t=double(sample)/32;
        const auto point=q0+(q1-q0)*t;
        const double roof=zAt(point);
        const double opening=pieceFloor0+(pieceFloor1-pieceFloor0)*t+2.35;
        if(!cathedral::roofWallContinuous(std::min(roof,flat),std::max(roof,flat),opening,
              bottom0+(bottom1-bottom0)*t,top0+(top1-top0)*t)){
         std::fprintf(stderr,"ROOF_WALL_SEAM_GAP: mixed_gallery x=%.6f y=%.6f\n",point.x,point.y);
        }
       }
       // Explicitly establish the state required by this architectural
       // surface; neighboring renderer passes may have disabled textures.
       if(!mixedOpen){
       textureWasEnabled=glIsEnabled(GL_TEXTURE_2D);
       depthWasEnabled=glIsEnabled(GL_DEPTH_TEST);
       cullingWasEnabled=glIsEnabled(GL_CULL_FACE);

       glGetBooleanv(GL_DEPTH_WRITEMASK,&depthWriteWasEnabled);
       // Mixed-roof walls are two-sided physical masonry. Restore both
       // depth writes and face visibility even if a prior translucent or
       // sprite pass left the renderer in an incompatible state.
       if(cullingWasEnabled){++mixedRoofCullingEnabled;glDisable(GL_CULL_FACE);}
       if(!depthWriteWasEnabled){++mixedRoofDepthWriteDisabled;glDepthMask(GL_TRUE);}
       if(!textureWasEnabled){++mixedRoofTextureDisabled;glEnable(GL_TEXTURE_2D);}
       if(!depthWasEnabled){++mixedRoofDepthDisabled;glEnable(GL_DEPTH_TEST);}
       glBindTexture(GL_TEXTURE_2D,art.basalt);
       if(!referenceDraw){auditedBegin(GL_QUADS);mixedOpen=true;}
       }
       // Keep stone courses continuous across the entire portal edge.
       // Previously each of 24 tiny patches restarted U at 0..1,
       // producing obvious vertical texture stripes and false seams.
       const double u0=std::sqrt(sector::len2(q0-boundary.a))*.5;
       const double u1=std::sqrt(sector::len2(q1-boundary.a))*.5;

       glColor3f(.43f,.45f,.48f);
       if(referenceDraw){auditedBegin(GL_QUADS);}
       glTexCoord2d(u0,bottom0*.5);v(q0,bottom0);
       glTexCoord2d(u1,bottom1*.5);v(q1,bottom1);
       glTexCoord2d(u1,top1*.5);v(q1,top1);
       glTexCoord2d(u0,top0*.5);v(q0,top0);
       if(referenceDraw){auditedEnd();}
       glColor3f(.38f,.40f,.43f);
       if(referenceDraw){auditedBegin(GL_QUADS);}
       glTexCoord2d(u0,top0*.5);v(q0,top0);
       glTexCoord2d(u1,top1*.5);v(q1,top1);
       glTexCoord2d(u1,bottom1*.5);v(q1,bottom1);
       glTexCoord2d(u0,bottom0*.5);v(q0,bottom0);
       if(referenceDraw){auditedEnd();}
       if(referenceDraw)restoreMixed();



       mixedRoofMinZ=std::min(mixedRoofMinZ,std::min(bottom0,bottom1));
       mixedRoofMaxZ=std::max(mixedRoofMaxZ,std::max(top0,top1));
       ++mixedRoofPatches;
      }
     }
     if(mixedOpen){auditedEnd();restoreMixed();}
    }
    if(verbosePortalAudit() && (!outdoorPair))
     std::fprintf(stderr,
      "MIXED_ROOF_UPPER_WALL: room=%zu neighbor=%d eligible=%d patches=%u "
      "clearance_rejected=%u crossing_rejected=%u flat_ceil=%.3f owner=vaulted_room "
      "z_min=%.3f z_max=%.3f texture_restored=%u depth_restored=%u "
      "depth_write_restored=%u culling_restored=%u material=basalt\n",
      index,neighborId,mixedRoofEligible?1:0,mixedRoofPatches,
      mixedRoofClearanceRejected,mixedRoofCrossingRejected,adjacent.ceil,
      mixedRoofPatches?mixedRoofMinZ:0.0,mixedRoofPatches?mixedRoofMaxZ:0.0,
      mixedRoofTextureDisabled,mixedRoofDepthDisabled,
      mixedRoofDepthWriteDisabled,mixedRoofCullingEnabled);
    if(verbosePortalAudit())std::fprintf(stderr,
     "VAULT_UNPAIRED_EDGE: room=%zu neighbor=%d reason=%s "
     "length=%.3f full_height=%d\n",
     index,neighborId,outdoorPair?"outdoor_transition":"neighbor_no_vault",
     edgeLength,boundary.lintel<=0.0?1:0);
    continue;
   }
   if(boundary.lintel<=0.0)++vaultFullHeightEdges;
   // v2.329: one bounded record per reciprocal roof edge. The aggregate
   // counters cannot identify WHICH neighboring room owns a visible gap.
   // Sample at the endpoints and midpoint to expose elevation disagreement
   // without generating any extra geometry or filling a doorway.
   if(boundary.lintel<=0.0){
    const auto auditRoofGap=[&](sector::V point){
     const double ours=zAt(point);
     const double theirs=vaultBoundaryElevation(adjacent,point);
     return (std::isfinite(ours)&&std::isfinite(theirs))
       ?std::abs(ours-theirs):-1.0;
    };
    const double gapA=auditRoofGap(boundary.a);
    const double gapM=auditRoofGap((boundary.a+boundary.b)*.5);
    const double gapB=auditRoofGap(boundary.b);
    const double maxGap=(gapA<0.0||gapM<0.0||gapB<0.0)
       ?-1.0:std::max(gapA,std::max(gapM,gapB));
    std::fprintf(stderr,
     "VAULT_EDGE_AUDIT: room=%zu neighbor=%d length=%.3f "
     "gap_start=%.3f gap_mid=%.3f gap_end=%.3f max_gap=%.3f "
     "classification=%s\n",
     index,neighborId,edgeLength,gapA,gapM,gapB,maxGap,
     maxGap<0.0?"invalid":(maxGap<=.025?"matched":"mismatched"));
   }
   // Do not create a wall across a doorway: the infill occupies only the
   // space above the opening and between the two actual vault elevations.
   const int jointSteps=std::clamp(static_cast<int>(std::ceil(std::min(edgeLength,12.0)*8.0)),16,96);
   OrderedArchitectureBatch jointBatch;
   bool jointBound=false;
   auto beginJoint=[&](){
    if(referenceDraw || !jointBound){glBindTexture(GL_TEXTURE_2D,art.basalt);jointBound=true;}
    if(!referenceDraw)jointBatch.begin(GL_QUADS);
   };
   for(int j=0;j<jointSteps;++j){
    const auto a=boundary.a+(boundary.b-boundary.a)*(double(j)/jointSteps);
    const auto b=boundary.a+(boundary.b-boundary.a)*(double(j+1)/jointSteps);
    // v2.91: sample the actual curved profiles at the midpoint. A long
    // linear quad between roof samples can cut through a vaulted ceiling.
    // Subdivide only when the profile visibly departs from a straight edge.
    const auto roofLevels=[&](sector::V point){
     const double ours=zAt(point);
     const double theirs=vaultBoundaryElevation(adjacent,point);
     // v2.325: preserve true roof elevations for full-height openings.
     // Clamping both elevations to the portal lintel can conceal a
     // mismatched vault and fabricate a wall at the wrong elevation.
     if(boundary.lintel<=0.0)
      return std::pair<double,double>{std::min(ours,theirs),
                                      std::max(ours,theirs)};
     return std::pair<double,double>{std::max(boundary.lintel,std::min(ours,theirs)),
                                     std::max(boundary.lintel,std::max(ours,theirs))};
    };
    const auto [lowA,highA]=roofLevels(a);
    const auto [lowB,highB]=roofLevels(b);
    // v2.323: A reciprocal full-height portal with matching roof
    // elevations has zero vertical joint span. The old shared-vault
    // renderer discarded it, even though the two independently tessellated
    // roof meshes can leave a visible seam at their common edge.
    // Close ONLY a narrow roof-edge seam, not the doorway: each endpoint
    // must retain 2.35 m of local walkable headroom on BOTH sides.
    if(boundary.lintel<=0.0 &&
       std::isfinite(lowA)&&std::isfinite(lowB)&&
       std::isfinite(highA)&&std::isfinite(highB) &&
       highA-lowA<=.025 && highB-lowB<=.025){
     const auto mid=(a+b)*.5;
     const auto [lowMid,highMid]=roofLevels(mid);
     // The end heights alone are insufficient for a curved vault: a
     // straight quad may cut through the roof at the segment midpoint.
     // Split at the actual sampled midpoint when curvature is measurable.
     if(!std::isfinite(lowMid)||!std::isfinite(highMid)||
        highMid-lowMid>.025){++vaultMismatchedSegments;continue;}
     const bool curvedSeam=std::abs(lowMid-(lowA+lowB)*.5)>.008;
     const int seamPatches=curvedSeam?2:1;
     constexpr double seamDepth=.065;
     for(int seam=0;seam<seamPatches;++seam){
      const auto pointA=seamPatches==1?a:(seam==0?a:mid);
      const auto pointB=seamPatches==1?b:(seam==0?mid:b);
      const double heightA=seamPatches==1?lowA:(seam==0?lowA:lowMid);
      const double heightB=seamPatches==1?lowB:(seam==0?lowMid:lowB);
      const double floorA=std::max(r.floorAt(pointA),adjacent.floorAt(pointA));
      const double floorB=std::max(r.floorAt(pointB),adjacent.floorAt(pointB));
      if(!std::isfinite(floorA)||!std::isfinite(floorB)||
         heightA-floorA<=2.35+seamDepth ||
         heightB-floorB<=2.35+seamDepth){
       ++vaultLowClearanceSegments;continue;
      }
      beginJoint();
      glColor3f(.40f,.42f,.46f);
       if(referenceDraw){auditedBegin(GL_QUADS);}
      glTexCoord2d(0,0);v(pointA,heightA-seamDepth);
      glTexCoord2d(1,0);v(pointB,heightB-seamDepth);
      glTexCoord2d(1,1);v(pointB,heightB+.012);
      glTexCoord2d(0,1);v(pointA,heightA+.012);
       if(referenceDraw){auditedEnd();}
      glColor3f(.37f,.39f,.42f);
       if(referenceDraw){auditedBegin(GL_QUADS);}
      glTexCoord2d(0,0);v(pointA,heightA+.012);
      glTexCoord2d(1,0);v(pointB,heightB+.012);
      glTexCoord2d(1,1);v(pointB,heightB-seamDepth);
      glTexCoord2d(0,1);v(pointA,heightA-seamDepth);
       if(referenceDraw){auditedEnd();}
      ++sharedVaultJoints;
      ++vaultMatchingSeams;
     }
     continue;
    }
    ++vaultDifferingRoofEdges;
    const auto midpoint=(a+b)*.5;
    const auto [lowMid,highMid]=roofLevels(midpoint);
    if(!std::isfinite(lowA)||!std::isfinite(lowB)||
       !std::isfinite(highA)||!std::isfinite(highB)||
       !std::isfinite(lowMid)||!std::isfinite(highMid))continue;
    const double curveError=std::max(std::abs(lowMid-(lowA+lowB)*.5),
                                     std::abs(highMid-(highA+highB)*.5));
    // v2.331: two long planar panels cannot faithfully cover a curved
    // 2–4 m upper-wall transition. Tessellate the sampled vault boundary
    // with a bounded, curvature-sensitive density; every vertex uses the
    // actual roof profile, not an interpolated height.
    const int patches=curveError>.012?2:1;
    for(int patch=0;patch<patches;++patch){
     const double t0=double(patch)/patches;
     const double t1=double(patch+1)/patches;
     const sector::V start=a+(b-a)*t0;
     const sector::V finish=a+(b-a)*t1;
     const auto [bottomStart,topStart]=roofLevels(start);
     const auto [bottomFinish,topFinish]=roofLevels(finish);
     if(!std::isfinite(bottomStart)||!std::isfinite(bottomFinish)||
        !std::isfinite(topStart)||!std::isfinite(topFinish))continue;
     // Keep the v2.90 intersection clipping on every subpatch.
     constexpr double jointMinHeight=.025;
     const double spanA=topStart-bottomStart,spanB=topFinish-bottomFinish;
     if(std::max(spanA,spanB)<=jointMinHeight){
      ++vaultThinJointSegments;continue;
     }
     sector::V jointA=start,jointB=finish;
     double jointLowA=bottomStart,jointLowB=bottomFinish;
     double jointHighA=topStart,jointHighB=topFinish;
     if(spanA<=jointMinHeight || spanB<=jointMinHeight){
      // v2.326: the difference between two Gothic vault profiles is
      // nonlinear. A linear intersection can create a triangular stone
      // flap at the roof joint. Locate the crossing on the ACTUAL
      // sampled profiles, with the same 20-step bounded search used by
      // the portal roof-skirt clipper.
      const bool firstInside=spanA>jointMinHeight;
      double inside=firstInside?0.0:1.0;
      double outside=firstInside?1.0:0.0;
      bool validIntersection=true;
      for(int iteration=0;iteration<20;++iteration){
       const double t=(inside+outside)*.5;
       const sector::V point=start+(finish-start)*t;
       const auto [lo,hi]=roofLevels(point);
       if(!std::isfinite(lo)||!std::isfinite(hi)){
        validIntersection=false;break;
       }
       if(hi-lo>jointMinHeight)inside=t;
       else outside=t;
      }
      if(!validIntersection)continue;
      const sector::V cut=start+(finish-start)*inside;
      const auto [cutLow,cutHigh]=roofLevels(cut);
      if(!std::isfinite(cutLow)||!std::isfinite(cutHigh)||
         cutHigh-cutLow<jointMinHeight-1e-7)continue;
      if(firstInside){jointB=cut;jointHighB=cutHigh;jointLowB=cutLow;}
      else {jointA=cut;jointHighA=cutHigh;jointLowA=cutLow;}
     }
     if(sector::len2(jointB-jointA)<=1e-12)continue;
     // v2.311: The joint's visual overlap must never project BELOW a
     // reciprocal portal lintel.  Previously the -.008 extension could
     // intrude into an otherwise correctly protected doorway aperture.
     // Solid shared walls keep the original small overlap for crack hiding.
     const bool jointIsPortal=boundary.neighbor>=0;
     // Full-height portals have no lintel. A large mismatch between the
     // two vaulted rooms must NOT be rendered as a hanging stone wall:
     // ensure the bottom of every patch is above walkable headroom in
     // BOTH rooms, at both endpoints. Unlike a normal lintelled portal,
     // this cannot assume a fixed opening height.
     if(jointIsPortal && boundary.lintel<=0.0){
      const double floorA=std::max(r.floorAt(jointA),adjacent.floorAt(jointA));
      const double floorB=std::max(r.floorAt(jointB),adjacent.floorAt(jointB));
      if(!std::isfinite(floorA)||!std::isfinite(floorB)||
         jointLowA-floorA<2.35 || jointLowB-floorB<2.35){
       ++vaultLowClearanceSegments;continue;
      }
     }
     // v2.330: a large mismatch is an upper-wall transition, not a
     // hairline seam. Check the midpoint of the curved profile too:
     // endpoint-only clearance can still create a hanging obstruction
     // where the vault sags between sampled vertices.
     if(jointIsPortal && boundary.lintel<=0.0){
      const auto centre=(jointA+jointB)*.5;
      const auto [centreLow,centreHigh]=roofLevels(centre);
      const double centreFloor=std::max(r.floorAt(centre),adjacent.floorAt(centre));
      if(!std::isfinite(centreLow)||!std::isfinite(centreHigh)||
         !std::isfinite(centreFloor)||centreLow-centreFloor<2.35){
       ++vaultLowClearanceSegments;continue;
      }
     }
     const double jointBottomA=jointIsPortal?std::max(boundary.lintel,jointLowA):jointLowA-.008;
     const double jointBottomB=jointIsPortal?std::max(boundary.lintel,jointLowB):jointLowB-.008;
     if(!std::isfinite(jointBottomA)||!std::isfinite(jointBottomB)||
        jointBottomA>=jointHighA+.018 || jointBottomB>=jointHighB+.018)continue;
      beginJoint();
     glColor3f(.52f,.53f,.56f);
       if(referenceDraw){auditedBegin(GL_QUADS);}
     glTexCoord2d(0,0);v(jointA,jointBottomA);
     glTexCoord2d(1,0);v(jointB,jointBottomB);
     glTexCoord2d(1,1);v(jointB,jointHighB+.018);
     glTexCoord2d(0,1);v(jointA,jointHighA+.018);
       if(referenceDraw){auditedEnd();}
     glColor3f(.46f,.47f,.50f);
       if(referenceDraw){auditedBegin(GL_QUADS);}
     glTexCoord2d(0,0);v(jointA,jointHighA+.018);
     glTexCoord2d(1,0);v(jointB,jointHighB+.018);
     glTexCoord2d(1,1);v(jointB,jointBottomB);
     glTexCoord2d(0,1);v(jointA,jointBottomA);
       if(referenceDraw){auditedEnd();}
     ++sharedVaultJoints;
     if(jointIsPortal && boundary.lintel<=0.0 &&
        std::max(jointHighA-jointLowA,jointHighB-jointLowB)>.50)
      ++vaultUpperWallPatches;
    }
   }
  }
  if(verbosePortalAudit() && (vaultFullHeightEdges || vaultNonreciprocal || vaultUnpaired || sharedVaultJoints))
   std::fprintf(stderr,
    "VAULT_BOUNDARY_AUDIT: room=%zu full_height=%u nonreciprocal=%u unpaired=%u "
    "matching_seams=%u mismatch_segments=%u low_clearance_segments=%u joints=%u "
    "differing_roof_edges=%u thin_joint_segments=%u upper_wall_patches=%u\n",
    index,vaultFullHeightEdges,vaultNonreciprocal,vaultUnpaired,
    vaultMatchingSeams,vaultMismatchedSegments,vaultLowClearanceSegments,sharedVaultJoints,
    vaultDifferingRoofEdges,vaultThinJointSegments,vaultUpperWallPatches);
  if(verbosePortalAudit() && (sharedVaultJoints))std::fprintf(stderr,
   "SHARED_VAULT_JOINTS: room=%zu patches=%u\n",index,sharedVaultJoints);
  if(verbosePortalAudit() && (adaptiveSeamPatches))std::fprintf(stderr,
   "ADAPTIVE_VAULT_SEAMS: patches=%u room_kind=%d\n",adaptiveSeamPatches,r.kind);
  glDisable(GL_TEXTURE_2D);
 }
 // v0.83: Removed the legacy crossing-vault renderer. It occupied the same
 // ceiling volume as the newer tessellated canopy, producing intersecting
 // beams and detached strips visible in the v0.82 screenshot.
 // v0.72: continuous tessellated groin-vault canopy, replacing four flat dark coffers.
 // Curved masonry facets close the overhead silhouette and receive a local warm/cool tint.
 // Decorative only: no changes to portals, collision, or the level topology.
 if(roomHasVaultCanopy(r) && !(std::getenv("RETRO_FPS_ISOLATE_PASS") && std::strcmp(std::getenv("RETRO_FPS_ISOLATE_PASS"),"vault_roof")==0) && vaultRoomAllowed){
  PrimitivePassScope roofAudit("vault_roof_geometry");
  double minX=1e9,maxX=-1e9,minY=1e9,maxY=-1e9;
  for(const auto& edge:r.walls){minX=std::min(minX,edge.a.x);maxX=std::max(maxX,edge.a.x);
   minY=std::min(minY,edge.a.y);maxY=std::max(maxY,edge.a.y);}
  const double sx=maxX-minX,sy=maxY-minY,h=r.ceil-r.floor;
  // Avoid submitting a four-sided canopy for invalid or non-finite room
  // bounds. The vault profile assumes a positive, finite footprint.
  const bool validCanopyBounds=std::isfinite(sx) && std::isfinite(sy) &&
   std::isfinite(h) && sx>1e-5 && sy>1e-5 && h>1e-5;
  if(validCanopyBounds && cathedral::hasVaultCanopy(r.outdoor,r.kind,int(r.walls.size()),sx,sy,h)){
   const double cx=(minX+maxX)*.5,cy=(minY+maxY)*.5;
   // v2.26: exact room bounds remove the old 1.5% inset roof seam.
   const double ex=sx*.5,ey=sy*.5;
   const auto vault=cathedral::profile(r.ceil,r.floor);
   // Smoothly curved four-sided vault, tessellated into connected stone panels.
   // A lower perimeter and raised center produce a readable vaulted silhouette.
   constexpr int segments=32; // v1.16: finer curved masonry tessellation
   const auto elevation=[&](double u,double v){
    return vault.elevation(u,v);
   };
   // v2.16: tile the existing generated stone atlas over the vault.
   // The material is deterministic and shared with cathedral masonry.
   glEnable(GL_TEXTURE_2D);
   glBindTexture(GL_TEXTURE_2D,art.basalt); // v2.70: use cathedral masonry, not factory ceiling atlas
   // All 1024 panels retain their exact geometry, material and per-vertex
   // room lighting. Reuse normalized profile samples across rooms/frames;
   // only the 1089 unique heightfield vertices are evaluated per room.
   // Cache only the fixed panel surface. Ribs and lamps remain live.
   const bool reuseCanopy=!referenceDraw&&!architectureTrace().enabled&&
    !primitiveAudit().enabled&&!activeGeometryProbe()&&!surfaceOwnerProbe();
   WallMeshKey canopyKey;
   const std::vector<WallMeshVertex>* panels=nullptr;
   if(reuseCanopy){
    // Exact footprint, profile and ordered room lights determine all attributes.
    canopyKey=wallMeshKey({cx,cy},{ex,ey},r.ceil,r.floor,segments,0,false,false,0,0,0,{},{});
    panels=staticCanopies.find(canopyKey);
   }
   if(panels){
    auditedBegin(GL_QUADS);
    for(const auto& item:*panels){
     glColor3f(item.color[0],item.color[1],item.color[2]);
     glTexCoord2d(item.uv[0],item.uv[1]);
     v({item.position[0],-item.position[2]},item.position[1]);
    }
    auditedEnd();
   }else{
   constexpr size_t panelVertices=4*segments*segments;
   const bool recordPanels=reuseCanopy&&staticCanopies.canReserve(panelVertices);
   std::vector<WallMeshVertex> surface;
   if(recordPanels)surface.reserve(panelVertices);
   static const cathedral::CanopyLattice<segments> lattice;
   std::array<double,(segments+1)*(segments+1)> heights{};
   for(int y=0;y<=segments;++y)for(int x=0;x<=segments;++x)
    heights[y*(segments+1)+x]=vault.elevation(lattice.vertex(x,y));
   auditedBegin(GL_QUADS);
   for(int y=0;y<segments;++y)for(int x=0;x<segments;++x){
    const auto& cell=lattice.cell(x,y);
    const double cyan=cell.cyan,amber=cell.amber;
    const float mortar=cell.grain,joint=0.f;
    const double zL=vault.elevation(cell.left),zR=vault.elevation(cell.right);
    const double zB=vault.elevation(cell.bottom),zT=vault.elevation(cell.top);
    const float facet=std::clamp(float((1.04+(zR-zL)*.18+(zT-zB)*.12)*cell.edgeShade),.72f,1.16f);
    const float stoneR=facet*(.72f+mortar+joint+float(amber*.14));
    const float stoneG=facet*(.53f+mortar+joint+float(cyan*.018+amber*.085));
    const float stoneB=facet*(.40f+mortar+joint+float(cyan*.035));
    const auto vaultVertex=[&](int ix,int iy){
     const double u=lattice.axis[ix],vv=lattice.axis[iy];
     const sector::V pos{cx+ex*u,cy+ey*vv};const double z=heights[iy*(segments+1)+ix];
     if(recordPanels){
      const auto rgb=wallLightColor(pos,z,stoneR*2.0f,stoneG*2.0f,stoneB*2.0f,false,false,0.,10.,.5);
      surface.emplace_back(pos,z,(u+1.)*3.0,(vv+1.)*3.0,rgb);
      glColor3f(rgb[0],rgb[1],rgb[2]);
     }else litWallVertex(pos,z,stoneR*2.0f,stoneG*2.0f,stoneB*2.0f);
     glTexCoord2d((u+1.)*3.0,(vv+1.)*3.0);v(pos,z);
    };
    vaultVertex(x,y);vaultVertex(x+1,y);
    vaultVertex(x+1,y+1);vaultVertex(x,y+1);
   }
   auditedEnd();
   if(recordPanels)staticCanopies.retain(std::move(canopyKey),std::move(surface));
   }
   // v2.70: keep the cathedral masonry atlas active for the profile-following
   // structural ribs. Previously these ribs were flat untextured gray polygons,
   // visually disconnecting them from the dressed-stone vault above.
   glEnable(GL_TEXTURE_2D);
   glBindTexture(GL_TEXTURE_2D,art.basalt);
   // v2.59.228: SINGLE-OWNER VAULT VISIBILITY RECONSTRUCTION.
   // The old roof had a second inset panel canopy, layered bay ribs,
   // hanging bosses, five full-span beams and crossing spines. Together
   // they obscured the pointed heightfield and produced large V silhouettes.
   // The tessellated pointed canopy above is now the only roof surface.
   // Restrained structural bands are sampled directly from that profile.
   // Door/portal/collision topology is untouched.
   const auto roofPoint=[&](double u,double vv,double depth){
    glTexCoord2d((u+1.)*3.0,(vv+1.)*3.0);
    v({cx+ex*u,cy+ey*vv},elevation(u,vv)-depth);
   };
   // v2.59.229: Profile-following roof bands are segmented into shallow
   // stone facets. Each segment uses the same vault elevation, avoiding
   // freestanding straight beams and preserving the single roof owner.
   // Two narrow transverse bands, not overlapping full-span solid beams.
   // Consecutive profile bands share the bound basalt texture.
   auditedBegin(GL_QUADS);
   for(int arch=0;arch<2;++arch){
    const double station=arch==0?-.36:.36;
    // Reserve the apex ridge corridor: crossing bands stop short of it.
    // This avoids stacked coplanar decorations at roof intersections.
    for(int k=0;k<64;++k){
     const double u0=-.98+1.96*k/64.,u1=-.98+1.96*(k+1)/64.;
     if(u0<.042 && u1>-.042)continue;
     const float mortarTone=(k%8==0)?1.16f:1.0f;
     glColor3f(.38f*mortarTone,.40f*mortarTone,.44f*mortarTone);
     roofPoint(u0,station-.024,.11);roofPoint(u1,station-.024,.11);
     roofPoint(u1,station+.024,.11);roofPoint(u0,station+.024,.11);
    }
   }
   // v2.70: two profile-conforming longitudinal spring ribs reinforce the
   // visual load path from vault to bearing wall. They remain inside the
   // canopy footprint, use the existing elevation profile, and never bridge
   // the apex or door opening with freestanding straight beams.
   for(int side=-1;side<=1;side+=2){
    const double lane=side*.62;
    for(int k=0;k<48;++k){
     const double v0=-.96+1.92*k/48.,v1=-.96+1.92*(k+1)/48.;
     const float shade=(k%6==0)?1.08f:1.f;
     glColor3f(.37f*shade,.39f*shade,.42f*shade);
     roofPoint(lane-.018,v0,.065);roofPoint(lane+.018,v0,.065);
     roofPoint(lane+.018,v1,.065);roofPoint(lane-.018,v1,.065);
    }
   }
   // A single narrow ridge accent follows the pointed apex.
   for(int k=0;k<64;++k){
    const double v0=-.96+1.92*k/64.,v1=-.96+1.92*(k+1)/64.;
    glColor3f(k%8==0?.49f:.42f,k%8==0?.43f:.37f,k%8==0?.37f:.32f);
    roofPoint(-.014,v0,.09);roofPoint(.014,v0,.09);
    roofPoint(.014,v1,.09);roofPoint(-.014,v1,.09);
   }
   auditedEnd();
   // v2.07: vault perimeter bearing line follows the actual canopy surface.
   // Draw only at the existing canopy's edge; no freestanding roof geometry.
   glDisable(GL_TEXTURE_2D);
   glColor3f(.44f,.42f,.39f);
   glLineWidth(3.f);
   auditedBegin(GL_LINE_LOOP);
   for(int side=0;side<4;++side)for(int k=0;k<16;++k){
    const double t=-1.+2.*k/16.;
    const double u=side==0?t:side==1?1.:side==2?-t:-1.;
    const double vv=side==0?-1.:side==1?t:side==2?1.:-t;
    const sector::V pos{cx+ex*u,cy+ey*vv};
    v(pos,elevation(u,vv)-.035); // v2.29: inset perimeter line below the vault
   }
   auditedEnd();
   // v2.59.220: retire old masonry joint overlays. They were drawn
   // at the canopy surface behind the inset coffer panels and introduced
   // redundant, competing lines across the roof composition.
   // v0.86: Remove the old diagonal groin ribbons. Their crossing strips
   // competed with the structural transverse ribs and created disconnected
   // fragments at the canopy perimeter. The continuous canopy remains intact.
   // Instead, follow the springline along all four edges with a restrained
   // masonry band that shares the exact vault boundary coordinates.
   // The entire untextured bearing strip shares material, pass and owner.
   // Retain the former per-quad submission for untimed A/B visual evidence.
   if(!referenceDraw)auditedBegin(GL_QUADS);
   for(int side=0;side<4;++side){
    for(int k=0;k<segments;++k){
     const double t0=-1.+2.*k/segments,t1=-1.+2.*(k+1)/segments;
     const auto edgePoint=[&](double t){
      if(side==0)return sector::V{cx+ex*t,cy-ey};
      if(side==1)return sector::V{cx+ex,cy+ey*t};
      if(side==2)return sector::V{cx+ex*t,cy+ey};
      return sector::V{cx-ex,cy+ey*t};
     };
     const sector::V a=edgePoint(t0),b=edgePoint(t1);
     const double za=elevation((a.x-cx)/ex,(a.y-cy)/ey);
     const double zb=elevation((b.x-cx)/ex,(b.y-cy)/ey);
     glColor3f(.43f,.41f,.38f); // stone springline rather than blue-green band
     if(referenceDraw)auditedBegin(GL_QUADS);
     // Keep the entire bearing band under the canopy surface. The old
     // +.025 top crossed the roof, causing a bright protruding seam.
     v(a,za-.16);v(b,zb-.16);v(b,zb-.025);v(a,za-.025);
     if(referenceDraw)auditedEnd();
    }
   }
   if(!referenceDraw)auditedEnd();
   // v2.59.208: remove the six overlapping 206 transverse strips and four
   // floating crossing bosses. Existing groin diagonals, central keystone,
   // and bay-boundary ribs provide one legible structural system instead.
   // No room, portal, door or collision topology is altered.
   // v2.27: no inset exists after v2.26; omit the old perimeter
   // spandrel quads (which would now be degenerate coplanar geometry).
   // v2.59.220: remove the four crossing diagonal beams and central boss.
   // Their giant X/V silhouettes competed with the new continuous vaulted
   // panel system. Existing transverse ribs and bearing corbels remain.
   // v2.59.220: the legacy perpendicular transverse rib grid, its corbels,
   // and crossing bosses are intentionally retired in canopy rooms. The
   // continuous 3-bay ribs above are now the only roof framing owner. Their
   // surface follows the same vault elevation, avoiding intersecting layers.
   // This does not alter room/door/portal geometry or player collision.
   // Paired hanging light housings have physical depth and colored emissive cores.
   // The surrounding ceiling and walls are already shaded by setRoomLights().
   // v2.59.336: the legacy cyan diffuser was drawn as a large transparent
   // surface beneath cathedral vaults. Keep the fixture and emitter, but
   // remove its broad translucent halo in Gothic rooms; other themes retain it.
   const bool gothicCanopy=(r.kind==72 || r.kind==73);
   for(int lamp=0;lamp<2;++lamp){
    const bool cool=lamp==0;
    const double lx=cx+(cool?-.34:.34)*ex,ly=cy;
    const double roof=elevation((lx-cx)/ex,0)-.20;
    const double bottom=roof-.48;
    const sector::V a{lx-.16,ly-.16},b{lx+.16,ly-.16};
    const sector::V c{lx+.16,ly+.16},d{lx-.16,ly+.16};
    glColor3f(.27f,.22f,.17f);
    auditedBegin(GL_QUADS);
    if(gothicCanopy){
     // A narrow bronze suspension reaches the owning vault; all faces stay
     // in the housing submission, with no extra material or blend pass.
     const sector::V stem[]={{lx-.035,ly-.035},{lx+.035,ly-.035},
                             {lx+.035,ly+.035},{lx-.035,ly+.035}};
     for(int face=0;face<4;++face){
      const auto p=stem[face],q=stem[(face+1)%4];
      const float tone=face==0?1.f:face==1?.78f:face==2?.60f:.86f;
      glColor3f(.36f*tone,.28f*tone,.17f*tone);
      v(p,roof-.04);v(q,roof-.04);
      v(q,elevation((q.x-cx)/ex,(q.y-cy)/ey)+.01);
      v(p,elevation((p.x-cx)/ex,(p.y-cy)/ey)+.01);
     }
     // Bronze rails, posts and recessed glass share one opaque submission.
     // Face tones provide material relief using existing vertex colors.
     const sector::V corners[]={a,b,c,d};
     const auto inset=[&](sector::V p){
      return sector::V{lx+(p.x-lx)*.76,ly+(p.y-ly)*.76};
     };
     for(int face=0;face<4;++face){
      const auto p=corners[face],q=corners[(face+1)%4];
      const auto ip=inset(p),iq=inset(q);
      const float tone=face==0?1.f:face==1?.78f:face==2?.60f:.86f;
      glColor3f(.46f*tone,.34f*tone,.19f*tone);
      v(p,bottom);v(q,bottom);v(iq,bottom+.075);v(ip,bottom+.075);
      glColor3f(.31f*tone,.25f*tone,.18f*tone);
      v(ip,roof-.075);v(iq,roof-.075);v(q,roof);v(p,roof);
      glColor3f(.17f*tone,.15f*tone,.12f*tone);
      v(p,bottom);v(ip,bottom+.075);v(ip,roof-.075);v(p,roof);
      v(iq,bottom+.075);v(q,bottom);v(q,roof);v(iq,roof-.075);
      // Brighter lower glass reads as a light source from floor level.
      glColor3f(cool?.30f:.86f,cool?.49f:.53f,cool?.62f:.24f);
      v(ip,bottom+.075);v(iq,bottom+.075);
      glColor3f(cool?.12f:.42f,cool?.24f:.25f,cool?.32f:.12f);
      v(iq,roof-.075);v(ip,roof-.075);
     }
     glColor3f(.24f,.20f,.15f);
     v(d,roof);v(c,roof);v(b,roof);v(a,roof);
    }else{
     v(a,bottom);v(b,bottom);v(b,roof);v(a,roof);
     v(b,bottom);v(c,bottom);v(c,roof);v(b,roof);
     v(c,bottom);v(d,bottom);v(d,roof);v(c,roof);
     v(d,bottom);v(a,bottom);v(a,roof);v(d,roof);
    }
    // Gothic housing and lens are opaque untextured quads: keep one stream.
    if(!gothicCanopy){auditedEnd();auditedBegin(GL_QUADS);}
    if(gothicCanopy)glColor3f(cool?.38f:.96f,cool?.68f:.66f,cool?.84f:.32f);
    else glColor3f(cool?.15f:.65f,cool?.44f:.29f,cool?.63f:.13f);
    const double lensScale=gothicCanopy?.76:1.;
    const double lensHeight=gothicCanopy?bottom+.075:bottom-.018;
    for(const auto p:{a,b,c,d})
     v({lx+(p.x-lx)*lensScale,ly+(p.y-ly)*lensScale},lensHeight);
    auditedEnd();
    // Layered diffuser: larger translucent halo below the emitter. Unlike
    // a flat neon stripe, this gives the fixture an identifiable light source.
    if(!gothicCanopy){
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    auditedBegin(GL_TRIANGLE_FAN);
    glColor4f(cool?.15f:.65f,cool?.44f:.29f,cool?.63f:.13f,.28f);
    v({lx,ly},bottom-.045);
    for(int i=0;i<=24;++i){
     const double t=6.283185307179586*double(i)/24.;
     glColor4f(cool?.15f:.65f,cool?.44f:.29f,cool?.63f:.13f,0.f);
     v({lx+std::cos(t)*.52,ly+std::sin(t)*.52},bottom-.045);
    }
    auditedEnd();glDepthMask(GL_TRUE);glDisable(GL_BLEND);
    } // Gothic cathedral: no large translucent diffuser plane.
   }
   glEnable(GL_TEXTURE_2D);
  }
 }
 // v2.61.0: Architectural material audit. Structural ribs and piers use
 // neutral warm stone rather than saturated blue-green debug-like shading.
 // Emissive lamps and gameplay indicators remain intentionally colored.
 // Roof ribs: genuinely thick geometry rather than the previous one-pixel lines.
 // v2.59.220: legacy diagonal roof crossbar is exclusively for flat-ceiling rooms.
 // Never place this arbitrary wall[0]-to-wall[2] diagonal through either vault mesh.
 if(!r.outdoor && !roomHasVaultCanopy(r) && !roomUsesAdaptiveVault(r) && r.kind!=72 && r.kind!=73 && r.walls.size()>=4 && r.ceil-r.floor>3.1){
  const sector::V a=r.walls[0].a,b=r.walls[2].a;
  if(sector::len2(b-a)>3.){glColor3f(c*.52f,c*.64f,c*.83f);
   wallQuad(a,b,r.ceil-.32,r.ceil-.32,r.ceil-.15,r.ceil-.15,1,art);
  }
 }
}

// Diagnostic controls belong to the sector executable actually launched by START_HERE.
// 0 normal, 1 architecture drawn without depth occlusion, 2 opaque solid walls hidden.
// Capture-only occlusion inspection: use the same F8/F9 renderer paths as gameplay.
// Only opt in via environment variable; ordinary gameplay remains unchanged.
static int captureArchitectureMode(){
 const char* mode=std::getenv("RETRO_FPS_CAPTURE_ARCH_MODE");
 if(!mode)return 0;
 if(std::string(mode)=="reveal")return 1;
 if(std::string(mode)=="hide_backing")return 2;
 return 0;
}
static int sectorArchitectureDiagnostic=captureArchitectureMode();
static bool sectorDoorHeaderVisible=true; // F10: isolate oversized door headers
static bool sectorOrnamentVisible=true; // F7: room architecture diagnostic
static bool sectorPortalHeadersVisible=true; // F12: upper portal masonry diagnostic
static bool sectorSolidWallsVisible=true; // F13: isolate solid backing walls (visual diagnostic only)
static bool sectorVaultSeamsVisible=true; // F11: shared vault seam diagnostic
static constexpr const char* sectorBuildIdentity=RETRO_FPS_IDENTITY;
void render(const sector::Game& game,double pitch,double eyeHeight,int width,int height,const Art& art,const Settings& settings,double animation,double flash){VaultOwnershipScope ownershipScope;if(wallVboEnabled())wallBuffers.beginLevel(game.factorySeed,game.seed);staticWallMeshes.beginLevel(game.factorySeed,game.seed);staticCanopies.beginLevel(game.factorySeed,game.seed);const auto& w=game.world;auto p=game.player;double angle=game.yaw;glViewport(0,0,width,height);glClearColor(.06f,.10f,.16f,1);
 if(surfaceOwnerProbe()){
  glClearStencil(0);glStencilMask(0xFF);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
  glEnable(GL_STENCIL_TEST);glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE);setStencilOwner("unscoped");
 }else {glDisable(GL_STENCIL_TEST);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);}
 glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDepthMask(GL_TRUE);glMatrixMode(GL_PROJECTION);glLoadIdentity();double aspect=double(width)/std::max(1,height);double nearPlane=.08,farPlane=120,fov=settings.fov;double top=nearPlane*std::tan(fov/2);glFrustum(-top*aspect,top*aspect,-top,top,nearPlane,farPlane);glMatrixMode(GL_MODELVIEW);glLoadIdentity();glRotated(-pitch*180/3.141592653589793,1,0,0);glRotated(sector::cameraViewYawDegrees(angle),0,1,0);glTranslated(-p.x,-eyeHeight,p.y);
 // v0.70: camera-local atmospheric depth cue for monumental indoor chambers.
 // OpenGL fixed-function fog is applied only to 3D geometry, never the HUD.
 const int atmosphereRoom=sector::locate(w,p);
 const bool cathedralAtmosphere=atmosphereRoom>=0 &&
  !w.rooms[atmosphereRoom].outdoor &&
  isGothicMasonryKind(w.rooms[atmosphereRoom].kind);
 // Camera-scoped policy: non-cathedral procedural games retain their atlases.
 cathedralViewWallContinuity=cathedralAtmosphere;

 if(cathedralAtmosphere){
  // v1.05: size-aware atmospheric perspective preserves distant arcade silhouettes.
  const auto& chamber=w.rooms[atmosphereRoom];
  double minX=1e9,maxX=-1e9,minY=1e9,maxY=-1e9;
  bool validAtmosphereBounds=!chamber.walls.empty();
  for(const auto& wall:chamber.walls){
   if(!std::isfinite(wall.a.x)||!std::isfinite(wall.a.y)||!std::isfinite(wall.b.x)||!std::isfinite(wall.b.y)){validAtmosphereBounds=false;break;}
   minX=std::min(minX,std::min(wall.a.x,wall.b.x));
   maxX=std::max(maxX,std::max(wall.a.x,wall.b.x));
   minY=std::min(minY,std::min(wall.a.y,wall.b.y));
   maxY=std::max(maxY,std::max(wall.a.y,wall.b.y));
  }
  const auto atmosphere=cathedral::atmosphere(validAtmosphereBounds?maxX-minX:0.0,validAtmosphereBounds?maxY-minY:0.0,
                                              chamber.ceil-chamber.floor,game.factorySeed);
  const GLfloat haze[4]={atmosphere.red,atmosphere.green,atmosphere.blue,1.f};
  glEnable(GL_FOG);glFogi(GL_FOG_MODE,GL_LINEAR);
  glFogfv(GL_FOG_COLOR,haze);
  glFogf(GL_FOG_START,atmosphere.start);glFogf(GL_FOG_END,atmosphere.end);
 }else glDisable(GL_FOG);

glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.15f);
 // Fixed-function distance fog matches the 1990s renderer and is bounded by the far plane.
 if(!cathedralAtmosphere){glEnable(GL_FOG);GLfloat fogColor[]={.055f,.075f,.095f,1.f};glFogfv(GL_FOG_COLOR,fogColor);
 glFogi(GL_FOG_MODE,GL_LINEAR);glFogf(GL_FOG_START,24.f);glFogf(GL_FOG_END,85.f);}
if(activeGeometryProbe())std::fprintf(stderr,"GEOMETRY_PROBE_ACTIVE: mode=%s executable=sector_demo\n",activeGeometryProbe()==1?"walls":"ceilings");
// v2.65: independent, opt-in render-pass diagnostics; normal output unchanged.
// These isolate COLOR/DEPTH contributions, not ownership of every visible pixel.
const auto isolatePass=[](){const char* p=std::getenv("RETRO_FPS_ISOLATE_PASS");return p?std::string(p):std::string();}();

// Validate reciprocal door geometry once per door rather than repeatedly per wall.
const auto doorRenderIndex=cathedral::renderDoorIndex(w,game.doors,isGothicMasonryKind);
for(size_t i=0;i<w.rooms.size();++i){ArchitectureTraceScope roomTrace(static_cast<int>(i));auto& r=w.rooms[i];const bool thresholdMasonry=cathedralAtmosphere || cathedral::thresholdMasonry(w,game.doors,i);gothicMasonryRoom=!r.outdoor && isGothicMasonryKind(r.kind);setRoomLights(r,game.factorySeed);if(isolatePass=="lighting")roomLights.clear();{PrimitivePassScope pass("floor");surface(r,false,art,thresholdMasonry);}{PrimitivePassScope pass("ceiling");const bool fogOn=glIsEnabled(GL_FOG)==GL_TRUE,alphaOn=glIsEnabled(GL_ALPHA_TEST)==GL_TRUE;beginRoofProbe();probeRoofColor=true;// Capture-only room attribution: suppress all planar ceiling submissions
// except the requested room. This makes a green ceiling hotspot traceable
// without changing normal rendering or touching the door/portal passes.
const char* ceilingRoomFilter=std::getenv("RETRO_FPS_CEILING_ROOM");
const bool ceilingRoomAllowed=!ceilingRoomFilter ||
 (std::string(ceilingRoomFilter)==std::to_string(i));
if(isolatePass!="ceiling" && ceilingRoomAllowed)surface(r,true,art,thresholdMasonry);probeRoofColor=false;endRoofProbe(fogOn,alphaOn);}
// Architectural detail is drawn after opaque wall backing below.
// This prevents later backing submissions from masking equal-depth trim.

// v2.70: isolate wall submissions by actual owning room. This is a capture-only
// diagnostic and intentionally preserves normal rendering when unset.
const char* wallRoomFilter=std::getenv("RETRO_FPS_WALL_ROOM");
const bool includeWallRoom=!wallRoomFilter || std::string(wallRoomFilter)==std::to_string(i);
// v2.76: Attribute cathedral material to the actual shared wall, not
// every wall of an adjacent procedural room. A room-wide override masked
// the source of green walls and could recolor unrelated corridors.
const auto& doorMatches=doorRenderIndex[i];
// Keep nearby cathedral threshold material local to each validated entrance.
// Duplicate door records on one wall cannot change the proximity predicate.
struct CathedralThresholdEdge { sector::V a,b,midpoint; };
std::vector<CathedralThresholdEdge> cathedralThresholdEdges;
if(!r.outdoor && !isGothicMasonryKind(r.kind)){
 for(size_t candidate=0;candidate<r.walls.size();++candidate){
  if(!doorMatches[candidate].gothicNeighbor)continue;
  const auto& edge=r.walls[candidate];
  const sector::V edgeDelta=edge.b-edge.a;
  const double edgeLength2=sector::len2(edgeDelta);
  if(!std::isfinite(edge.a.x)||!std::isfinite(edge.a.y)||
     !std::isfinite(edge.b.x)||!std::isfinite(edge.b.y)||
     !std::isfinite(edgeLength2)||edgeLength2<1e-8)continue;
  cathedralThresholdEdges.push_back({edge.a,edge.b,(edge.a+edge.b)*.5});
 }
}
constexpr double cathedralThresholdRadius2=2.5*2.5;
// v2.106: Capture-only wall-level isolation. Together with WALL_ROOM this
// identifies the actual wall submission behind a persistent colored patch.
// Invalid or absent values leave the ordinary renderer unchanged.
const char* diagnosticWallIndexText=std::getenv("RETRO_FPS_WALL_INDEX");
int diagnosticWallIndex=-1;
if(diagnosticWallIndexText && *diagnosticWallIndexText){
 char* end=nullptr;
 const long parsed=std::strtol(diagnosticWallIndexText,&end,10);
 if(end!=diagnosticWallIndexText && *end=='\0' && parsed>=0 &&
    parsed<=static_cast<long>(std::numeric_limits<int>::max()))
  diagnosticWallIndex=static_cast<int>(parsed);
}
for(size_t wallIndex=0;wallIndex<r.walls.size();++wallIndex){
 if(diagnosticWallIndex>=0 && includeWallRoom &&
    wallIndex!=static_cast<size_t>(diagnosticWallIndex))continue;
 PrimitivePassScope pass("wall_or_portal");auto& wall=r.walls[wallIndex];
 if(!includeWallRoom)continue;
 // Classify closed animated doors by their reciprocal door record, not
 // solely wall.neighbor: closed doors commonly advertise neighbor=-1.
 // This is essential for trustworthy portal-versus-solid diagnostic captures.
 // A generated neighbor must refer to a real, different room. Invalid
 // neighbors are solid walls unless an independently validated door owns them.
 // This avoids routing corrupted portal references through the open-portal
 // geometry path (which can expose the clear color behind cathedral walls).
 // v2.84: raw neighbor indices are not proof of shared geometry.
 // A stale procedural link can otherwise suppress a real solid wall and
 // expose the background through a false portal. Require a reciprocal,
 // geometrically coincident edge before trusting a non-door connection.
 int resolvedWallNeighbor=wall.neighbor;
 if(resolvedWallNeighbor==static_cast<int>(i) || resolvedWallNeighbor<0 ||
    static_cast<size_t>(resolvedWallNeighbor)>=w.rooms.size()){
  resolvedWallNeighbor=-1;
 }else{
  constexpr double portalEndpointTolerance2=.04*.04;
  const auto closePortalPoint=[&](sector::V p,sector::V q){
   return std::isfinite(p.x)&&std::isfinite(p.y)&&
          std::isfinite(q.x)&&std::isfinite(q.y)&&
          sector::len2(p-q)<=portalEndpointTolerance2;
  };
  const auto& candidate=w.rooms[resolvedWallNeighbor];
  // v2.351: A single matching reciprocal portal is necessary. Previously
  // any coincident reciprocal wall counted, even if two contradictory edges
  // occupied the same boundary or disagreed about its aperture. In that
  // situation both walls could skip solid backing, exposing the void.
  size_t matchingPortalEdges=0;
  bool apertureMatches=false;
  for(const auto& back:candidate.walls){
   if(back.neighbor!=static_cast<int>(i))continue;
   const bool sameEdge=
    (closePortalPoint(back.a,wall.a)&&closePortalPoint(back.b,wall.b))||
    (closePortalPoint(back.a,wall.b)&&closePortalPoint(back.b,wall.a));
   if(!sameEdge)continue;
   ++matchingPortalEdges;
   const bool candidateApertureMatches=std::isfinite(back.sill)&&std::isfinite(back.lintel)&&
    std::isfinite(wall.sill)&&std::isfinite(wall.lintel)&&
    std::abs(back.sill-wall.sill)<=.04 &&
    // Full-height apertures use any nonpositive lintel sentinel.
    // Match the spandrel validator rather than blocking valid passages.
    ((back.lintel<=0.0 && wall.lintel<=0.0) ||
     (back.lintel>0.0 && wall.lintel>0.0 &&
      std::abs(back.lintel-wall.lintel)<=.04));
   apertureMatches=apertureMatches||candidateApertureMatches;
  }
  if(matchingPortalEdges!=1 || !apertureMatches){
   std::fprintf(stderr,
    "PORTAL_BACKING_FALLBACK: room=%zu wall=%zu neighbor=%d "
    "matches=%zu aperture_match=%d\\n",
    i,wallIndex,resolvedWallNeighbor,matchingPortalEdges,
    apertureMatches?1:0);
   resolvedWallNeighbor=-1;
  }
 }
 // A valid reciprocal door is authoritative even when a stale neighbor
 // index still points at a different generated room.
 const auto& currentDoorMatch=doorMatches[wallIndex];
 if(currentDoorMatch.first)resolvedWallNeighbor=currentDoorMatch.neighbor;
 const bool hasValidPortalNeighbor=resolvedWallNeighbor>=0 &&
   static_cast<size_t>(resolvedWallNeighbor)<w.rooms.size();
 if(isolatePass=="solid_walls" && !hasValidPortalNeighbor)continue;
 if(isolatePass=="portals" && hasValidPortalNeighbor)continue;

 // A portal is shared by two rooms. Its masonry should retain the Gothic
 // atlas when EITHER side is a cathedral; otherwise the adjoining procedural
 // room can paint its half of the opening with a green factory wall atlas.
 // Scope the override to this wall so unrelated procedural rooms are unchanged.
 struct PortalMasonryScope {
  bool previous;
  explicit PortalMasonryScope(bool cathedralEdge):previous(gothicMasonryRoom){
   gothicMasonryRoom=gothicMasonryRoom||cathedralEdge;
  }
  ~PortalMasonryScope(){gothicMasonryRoom=previous;}
 } portalMasonry((hasValidPortalNeighbor &&
   !r.outdoor &&
   (roomHasVaultCanopy(r)||roomUsesAdaptiveVault(r))) ||
   (hasValidPortalNeighbor &&
   !w.rooms[resolvedWallNeighbor].outdoor &&
   (isGothicMasonryKind(w.rooms[resolvedWallNeighbor].kind) ||
    // v2.354: Mixed vaulted/ordinary-room portals must inherit the
    // vaulted neighbor's stone palette. The earlier kind-only test
    // missed non-Gothic room classifications with Gothic vaults,
    // leaving green procedural materials along the shared doorway.
    roomHasVaultCanopy(w.rooms[resolvedWallNeighbor]) ||
    roomUsesAdaptiveVault(w.rooms[resolvedWallNeighbor]))) ||
   std::any_of(cathedralThresholdEdges.begin(),cathedralThresholdEdges.end(),
    [&](const CathedralThresholdEdge& entrance){
     // v2.93: A wall-local override still recolors an entire wallQuad.
     // Never paint a long procedural wall Gothic just because its midpoint
     // happens to pass close to a cathedral doorway. Keep the transition
     // restricted to genuinely short, finite entrance-adjacent segments.
     const sector::V delta=wall.b-wall.a;
     const double length2=sector::len2(delta);
     if(!std::isfinite(length2)||length2<1e-8||length2>25.0 ||
        !std::isfinite(entrance.midpoint.x)||!std::isfinite(entrance.midpoint.y))return false;
     const sector::V midpoint=(wall.a+wall.b)*.5;
     // Midpoint proximity alone can recolor the opposite corridor wall.
     // Restrict the stone threshold to walls physically joined to the
     // cathedral doorway, allowing small procedural coordinate drift.
     constexpr double thresholdJoinTolerance2=.04*.04;
     const auto joined=[&](sector::V p,sector::V q){
      return std::isfinite(p.x)&&std::isfinite(p.y)&&
             std::isfinite(q.x)&&std::isfinite(q.y)&&
             sector::len2(p-q)<=thresholdJoinTolerance2;
     };
     const bool touchesDoorway=joined(wall.a,entrance.a)||joined(wall.a,entrance.b)||
       joined(wall.b,entrance.a)||joined(wall.b,entrance.b);
     return touchesDoorway && std::isfinite(midpoint.x)&&std::isfinite(midpoint.y)&&
       sector::len2(midpoint-entrance.midpoint)<=cathedralThresholdRadius2;
    }));
 // v2.100: A reciprocal room portal is not necessarily a door. Some
 // generated cathedral connections are open arches or broad room seams;
 // a stone doorstep across those openings creates an unintended stripe.
 // Require an actual, geometrically validated door before drawing a sill.
 const bool hasValidatedCathedralDoor=hasValidPortalNeighbor &&
   currentDoorMatch.first && currentDoorMatch.neighbor==resolvedWallNeighbor;
 // v2.97: Give the corridor side of a verified cathedral doorway a
 // narrow, physical stone threshold. The previous wall-only transition
 // left the generic seed-colored floor atlas exposed immediately beneath
 // the Gothic door frame. This is a visual overlay, not collision geometry.
 // Restrict it to the non-Gothic indoor side of a reciprocal portal.
 if(!r.outdoor && !isGothicMasonryKind(r.kind) &&
    hasValidatedCathedralDoor && !w.rooms[resolvedWallNeighbor].outdoor &&
    isGothicMasonryKind(w.rooms[resolvedWallNeighbor].kind)){
  const sector::V span=wall.b-wall.a;
  const double length2=sector::len2(span);
  if(std::isfinite(wall.a.x)&&std::isfinite(wall.a.y)&&
     std::isfinite(wall.b.x)&&std::isfinite(wall.b.y)&&
     std::isfinite(length2)&&length2>1e-6 && length2<144.0){
   const sector::V inward=roomFacingNormal(r,span);
   const double inwardLength2=sector::len2(inward);
   if(std::isfinite(inward.x)&&std::isfinite(inward.y)&&
      std::isfinite(inwardLength2)&&inwardLength2>1e-8){
    // v2.98: Three separate stone courses create a readable threshold
    // rather than one stretched texture. Preserve the original sloped floor
    // and render-state settings on every generated portal.
    // v2.101: A longer paved approach makes the cathedral transition visible
    // beyond the narrow door sill. The strip stays inside the corridor and
    // follows its floor slope; it does not create collision geometry.
    // Clamp the depth against the room's other wall half-planes so a narrow
    // corridor cannot receive paving beyond its opposite boundary.
    double safeDepth=1.32;
    for(size_t otherIndex=0;otherIndex<r.walls.size();++otherIndex){
     if(otherIndex==wallIndex)continue;
     const auto& other=r.walls[otherIndex];
     const sector::V otherEdge=other.b-other.a;
     const double edgeLength2=sector::len2(otherEdge);
     if(!std::isfinite(edgeLength2)||edgeLength2<1e-8)continue;
     const sector::V otherInward=roomFacingNormal(r,otherEdge);
     const double advance=sector::dot(otherInward,inward);
     if(advance>=-1e-6)continue;
     const double clearance=std::min(sector::dot(otherInward,wall.a-other.a),
                                      sector::dot(otherInward,wall.b-other.a));
     if(std::isfinite(clearance))safeDepth=std::min(safeDepth,std::max(0.0,(clearance-.08)/(-advance)));
    }
    // v2.300: A half-plane clearance is insufficient for concave corridors.
    // Verify the complete paving footprint against the actual room boundary.
    // Treat points on the boundary as inside, but reject non-finite points.
    const auto insideThresholdRoom=[&](const sector::V& point){
     if(!std::isfinite(point.x)||!std::isfinite(point.y))return false;
     bool inside=false;
     for(const auto& boundary:r.walls){
      const sector::V a=boundary.a,b=boundary.b;
      if(!std::isfinite(a.x)||!std::isfinite(a.y)||
         !std::isfinite(b.x)||!std::isfinite(b.y))return false;
      const sector::V ab=b-a,ap=point-a;
      const double len2=sector::len2(ab);
      if(len2>1e-12){
       const double t=sector::dot(ap,ab)/len2;
       const double cross=ab.x*ap.y-ab.y*ap.x;
       if(t>=-1e-8 && t<=1.+1e-8 &&
          cross*cross<=1e-12*len2)return true;
      }
      if((a.y>point.y)!=(b.y>point.y)){
       const double intersection=a.x+(point.y-a.y)*(b.x-a.x)/(b.y-a.y);
       if(point.x<intersection)inside=!inside;
      }
     }
     return inside;
    };
    // v2.301: Sampling alone misses a narrow concave notch between grid
    // points. Detect proper crossings of paving edges with the actual room
    // boundary; endpoint touches are allowed for the entrance wall.
    const auto thresholdEdgeCrossesBoundary=[&](const sector::V& a,const sector::V& b){
     const auto orient=[](const sector::V& p,const sector::V& q,const sector::V& v){
      return (q.x-p.x)*(v.y-p.y)-(q.y-p.y)*(v.x-p.x);
     };
     for(const auto& boundary:r.walls){
      const double o1=orient(a,b,boundary.a);
      const double o2=orient(a,b,boundary.b);
      const double o3=orient(boundary.a,boundary.b,a);
      const double o4=orient(boundary.a,boundary.b,b);
      if(!std::isfinite(o1)||!std::isfinite(o2)||
         !std::isfinite(o3)||!std::isfinite(o4))return true;
      // Only strict interior intersections: a shared doorway endpoint or
      // coincident entrance edge must not suppress otherwise valid paving.
      if(((o1>1e-9&&o2< -1e-9)||(o1< -1e-9&&o2>1e-9))&&
         ((o3>1e-9&&o4< -1e-9)||(o3< -1e-9&&o4>1e-9)))return true;
     }
     return false;
    };
    // Sample the entire rectangle and reject boundary crossings between
    // sample positions, including concave notches narrower than the grid.
    const auto thresholdFootprintInside=[&](double depth){
     const sector::V span=wall.b-wall.a;
     for(int i=0;i<=8;++i){
      const sector::V base=wall.a+span*(static_cast<double>(i)/8.);
      for(int j=1;j<=4;++j){
       const sector::V point=base+inward*(depth*j/4.);
       if(!insideThresholdRoom(point))return false;
       if(j==4 && thresholdEdgeCrossesBoundary(base,point))return false;
      }
     }
     // v2.302: Proper edge crossings alone miss a concave notch whose tip
     // falls wholly inside the paving footprint, or whose edge only touches
     // a sampled line. Reject any non-entrance boundary vertex or midpoint
     // strictly inside the proposed rectangle, including collinear contacts.
     const double spanLen2=sector::len2(span);
     const double inwardLen2=sector::len2(inward);
     if(!std::isfinite(spanLen2)||spanLen2<1e-12||
        !std::isfinite(inwardLen2)||inwardLen2<1e-12)return false;
     const auto intrudesIntoThreshold=[&](const sector::V& point){
      const sector::V relative=point-wall.a;
      const double along=sector::dot(relative,span)/spanLen2;
      const double forward=sector::dot(relative,inward)/inwardLen2;
      // Exclude the shared entrance and its endpoints, but include a
      // boundary tip touching the far edge of the paving.
      return std::isfinite(along)&&std::isfinite(forward)&&
             along>1e-7&&along<1.-1e-7&&
             forward>1e-7&&forward<=depth+1e-7;
     };
     for(size_t boundaryIndex=0;boundaryIndex<r.walls.size();++boundaryIndex){
      if(boundaryIndex==wallIndex)continue;
      const auto& boundary=r.walls[boundaryIndex];
      if(intrudesIntoThreshold(boundary.a)||
         intrudesIntoThreshold(boundary.b)||
         intrudesIntoThreshold((boundary.a+boundary.b)*.5))return false;
     }
     // Cross-check every horizontal depth band against narrow wall notches.
     for(int j=1;j<=4;++j){
      const sector::V offset=inward*(depth*j/4.);
      if(thresholdEdgeCrossesBoundary(wall.a+offset,wall.b+offset))return false;
     }
     return true;
    };
    // Reduce decorative depth rather than placing stone beyond a concave
    // room boundary. If even the minimum depth fails, omit the overlay.
    // v2.303: Preserve as much safe stone paving as the actual room allows.
    // Repeated halving discarded up to half of the usable depth and could
    // suppress a perfectly valid narrow threshold. First validate the
    // minimum, then binary-search the deepest verified footprint.
    constexpr double minimumThresholdDepth=.25;
    if(std::isfinite(safeDepth) && safeDepth>=minimumThresholdDepth &&
       !thresholdFootprintInside(safeDepth)){
     if(!thresholdFootprintInside(minimumThresholdDepth)){
      safeDepth=0.;
     }else{
      double validDepth=minimumThresholdDepth;
      double invalidDepth=safeDepth;
      for(int iteration=0;iteration<12;++iteration){
       const double candidate=(validDepth+invalidDepth)*.5;
       if(thresholdFootprintInside(candidate))validDepth=candidate;
       else invalidDepth=candidate;
      }
      // Margin keeps the paving away from the obstructing boundary.
      safeDepth=std::max(minimumThresholdDepth,validDepth-.005);
     }
    }
    // v2.297: Never expand a computed clearance into a neighboring wall.
    // Earlier forcing safeDepth to .25 could push a threshold outside narrow
    // corridors and make a floating or overlapping stone slab. Suppress the
    // overlay when there is insufficient verified clearance instead.
    if(std::isfinite(safeDepth) && safeDepth>=.25){
    // v2.299: Only touch GL state when threshold geometry will be emitted.
    PrimitivePassScope thresholdPass("floor");
    const bool cullEnabled=glIsEnabled(GL_CULL_FACE)==GL_TRUE;
    GLfloat previousColor[4]={1.f,1.f,1.f,1.f};
    glGetFloatv(GL_CURRENT_COLOR,previousColor);
    const bool textureEnabled=glIsEnabled(GL_TEXTURE_2D)==GL_TRUE;
    const GLint oldTexture=[](){GLint id=0;glGetIntegerv(GL_TEXTURE_BINDING_2D,&id);return id;}();
    if(cullEnabled)glDisable(GL_CULL_FACE);
    if(!textureEnabled)glEnable(GL_TEXTURE_2D);
    const double depthScale=safeDepth/1.32;
    const double distances[]={.06*depthScale,.20*depthScale,1.12*depthScale,1.32*depthScale};
    for(int course=0;course<3;++course){
     const sector::V nearA=wall.a+inward*distances[course];
     const sector::V nearB=wall.b+inward*distances[course];
     const sector::V farA=wall.a+inward*distances[course+1];
     const sector::V farB=wall.b+inward*distances[course+1];
     const double z0=r.floorAt(nearA)+.012,z1=r.floorAt(nearB)+.012;
     const double z2=r.floorAt(farB)+.012,z3=r.floorAt(farA)+.012;
     if(!std::isfinite(z0)||!std::isfinite(z1)||
        !std::isfinite(z2)||!std::isfinite(z3))continue;
     // Narrow border stones flank a larger central carved-stone course.
     glBindTexture(GL_TEXTURE_2D,course==1?art.cathedralFloor:art.cathedralFloorAlt);
     const float shade=course==1?.86f:.69f;
     glColor3f(shade,shade*.96f,shade*.89f);
     auditedBegin(GL_QUADS);
     glTexCoord2d(0.,0.);v(nearA,z0);
     glTexCoord2d(std::sqrt(length2)*.18,0.);v(nearB,z1);
     glTexCoord2d(std::sqrt(length2)*.18,distances[course+1]-distances[course]);v(farB,z2);
     glTexCoord2d(0.,distances[course+1]-distances[course]);v(farA,z3);
     auditedEnd();
    }
    // v2.99: Recessed cross-joints break the central threshold into
    // individually readable stone blocks. These are decorative floor
    // overlays only: no collision geometry or door aperture changes.
    // Use a bounded number of joints, independent of long portal spans.
    const double spanLength=std::sqrt(length2);
    const int blockCount=std::clamp(static_cast<int>(std::ceil(spanLength/1.15)),1,12);
    if(blockCount>1){
     glBindTexture(GL_TEXTURE_2D,art.cathedralFloorAlt);
     glColor3f(.36f,.34f,.31f);
     const double jointHalfWidth=std::min(.018,spanLength/(blockCount*10.));
     bool jointBatchOpen=false;
     for(int joint=1;joint<blockCount;++joint){
      const double t=static_cast<double>(joint)/blockCount;
      const double dt=jointHalfWidth/spanLength;
      const sector::V left=wall.a+span*(t-dt);
      const sector::V right=wall.a+span*(t+dt);
      const sector::V a0=left+inward*distances[1],b0=right+inward*distances[1];
      const sector::V a1=left+inward*distances[2],b1=right+inward*distances[2];
      const double h0=r.floorAt(a0)+.017,h1=r.floorAt(b0)+.017;
      const double h2=r.floorAt(b1)+.017,h3=r.floorAt(a1)+.017;
      if(!std::isfinite(h0)||!std::isfinite(h1)||
         !std::isfinite(h2)||!std::isfinite(h3))continue;
      if(referenceDraw||!jointBatchOpen){auditedBegin(GL_QUADS);jointBatchOpen=true;}
      glTexCoord2d(0.,0.);v(a0,h0);
      glTexCoord2d(1.,0.);v(b0,h1);
      glTexCoord2d(1.,1.);v(b1,h2);
      glTexCoord2d(0.,1.);v(a1,h3);
      if(referenceDraw){auditedEnd();jointBatchOpen=false;}
     }
     if(jointBatchOpen)auditedEnd();
    }
    // v2.299: Restore every mutated state on the same guarded draw path.
    glColor4fv(previousColor);
    glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(oldTexture));
    if(!textureEnabled)glDisable(GL_TEXTURE_2D);
    if(cullEnabled)glEnable(GL_CULL_FACE);
    } // v2.297: sufficient corridor clearance

   }
  }
 }
 // v2.70 wall ownership ledger: exact wall coordinates and material choice.
 // Opt-in, never changes the normal render path. The file can be correlated
 // with the existing green heatmap and room-specific capture filters.
 if(const char* ledger=std::getenv("RETRO_FPS_WALL_LEDGER"); ledger && *ledger=='1'){
  static std::ofstream wallLedger;
  static bool ledgerReady=false;
  static uint32_t ledgerSeed=0;
  static const sector::World* ledgerWorld=nullptr;
  static std::set<std::pair<size_t,size_t>> loggedWalls;
  // Regeneration can reuse the same Game storage. Reset the capture whenever
  // the generated world seed or World object changes, otherwise a previous
  // world's (room,wall) keys suppress valid observations in the new world.
  if(ledgerReady && (ledgerSeed!=game.factorySeed || ledgerWorld!=&w)){
   wallLedger.close();
   loggedWalls.clear();
   ledgerReady=false;
  }
  if(!ledgerReady){
   ledgerSeed=game.factorySeed;
   ledgerWorld=&w;
   std::filesystem::create_directories("reports");
   wallLedger.open("reports/cathedral_wall_material_ledger.csv",std::ios::trunc);
   if(wallLedger)wallLedger<<"room,wall,room_kind,neighbor,neighbor_kind,portal,stone_atlas,ax,ay,bx,by,edge_length,sill,lintel,room_floor,room_ceil,neighbor_floor,neighbor_ceil,oversize_candidate\n";
   ledgerReady=true;
  }
  if(wallLedger && loggedWalls.insert({i,wallIndex}).second){
   const bool validNeighbor=hasValidPortalNeighbor;
   wallLedger<<i<<','<<wallIndex<<','<<r.kind<<','<<resolvedWallNeighbor<<','
             <<(validNeighbor?w.rooms[resolvedWallNeighbor].kind:-1)<<','<<int(validNeighbor)<<','
             <<int(gothicMasonryRoom)<<','<<wall.a.x<<','<<wall.a.y<<','
             <<wall.b.x<<','<<wall.b.y<<','
             <<std::sqrt(sector::len2(wall.b-wall.a))<<','
             <<wall.sill<<','<<wall.lintel<<','
             <<r.floor<<','<<r.ceil<<','
             <<(validNeighbor?w.rooms[resolvedWallNeighbor].floor:0.0)<<','
             <<(validNeighbor?w.rooms[resolvedWallNeighbor].ceil:0.0)<<','
             <<int(std::sqrt(sector::len2(wall.b-wall.a))>12.0 &&
                    r.ceil-r.floor>10.0)<<'\n';
  }
 }
 // v2.356: audit actual large wall envelopes before changing geometry.
 if(verbosePortalAudit()){
 const double auditEdgeLength=std::sqrt(sector::len2(wall.b-wall.a));
 if(std::isfinite(auditEdgeLength)&&auditEdgeLength>12.0 &&
    std::isfinite(r.floor)&&std::isfinite(r.ceil)&&r.ceil-r.floor>10.0){
  std::fprintf(stderr,
   "OVERSIZE_WALL_ENVELOPE: room=%zu wall=%zu neighbor=%d "
   "portal=%d width=%.3f floor=%.3f ceil=%.3f "
   "sill=%.3f lintel=%.3f\n",
   i,wallIndex,resolvedWallNeighbor,hasValidPortalNeighbor?1:0,
   auditEdgeLength,r.floor,r.ceil,wall.sill,wall.lintel);
 }
 }
 WallAuditScope auditScope(static_cast<int>(i),static_cast<int>(wallIndex),wall.neighbor,"sector_wall_or_portal");
 // A door's animated panel is the actual surface, not a solid wall behind it.
 // v2.77: only an in-bounds reciprocal door can own this wall.
 // Previously an orphaned door record could suppress an otherwise valid
 // solid wall and leave the factory background exposed through the opening.
 const sector::Door* portalDoor=currentDoorMatch.first;
 const bool isDoor=portalDoor!=nullptr;
  if(isDoor){
   WallAuditScope doorAudit(static_cast<int>(i),static_cast<int>(wallIndex),wall.neighbor,"door_header_or_frame");
   // v2.38: animated doors keep their own full-height header; the shared
   // vault spandrel path is restricted to non-door portal boundaries.
   // The reciprocal portal remains valid even while closed (neighbor == -1).
   // Draw the entire solid header above the shared portal aperture on EACH side.
   // A shared aperture must use the same vertical bounds as the animated leaves.
   const int otherIndex=(portalDoor->room==(int)i)?portalDoor->otherRoom:portalDoor->room;
   // v2.59.97: malformed reciprocal door ownership must never index outside
   // the world. Preserve the opening instead of synthesizing a full-height wall.
   if(otherIndex<0 || static_cast<size_t>(otherIndex)>=w.rooms.size()){
    std::cerr<<"ARCH_DOOR_INVALID_NEIGHBOR room="<<i<<" wall="<<wallIndex
             <<" neighbor="<<otherIndex<<"\n";
    continue;
   }
   const auto& neighbor=w.rooms[otherIndex];
   const double floor=std::max({r.floorAt(wall.a),r.floorAt(wall.b),neighbor.floorAt(wall.a),neighbor.floorAt(wall.b),wall.sill});
   const double ceiling=std::min({r.ceil,neighbor.ceil,wall.lintel>0?wall.lintel:1e6});
   const double apertureTop=std::min(ceiling,floor+2.4);
   if(!std::isfinite(floor)||!std::isfinite(apertureTop)||apertureTop<=floor+.01)continue;
   // v2.59.97: record the actual generated door aperture, not an inferred
   // portal from a wall's neighbor field (closed doors can have neighbor=-1).
   // The audit uses the same coordinates and vertical limits as the door frame.
   if(wallAudit().enabled){
    std::filesystem::create_directories("reports");
    static std::ofstream apertureAudit("reports/cathedral_door_apertures.csv",std::ios::trunc);
    static bool apertureHeader=false;
    if(apertureAudit){
     if(!apertureHeader){apertureAudit<<"room,wall,other_room,ax,ay,bx,by,floor,top\n";apertureHeader=true;}
     apertureAudit<<i<<','<<wallIndex<<','<<otherIndex<<','
                  <<wall.a.x<<','<<wall.a.y<<','<<wall.b.x<<','<<wall.b.y<<','
                  <<floor<<','<<apertureTop<<'\n';
    }
   }

   // v2.59.97: The old single header quad made a towering pale slab above
   // a 2.4m doorway. Follow the actual vault profile along the entire edge,
   // with a dark stone finish and bounded segments. This is still a solid
   // spandrel above the opening; it cannot cover the walkable aperture.
   const bool vaultedDoor=roomHasVaultCanopy(r)||roomUsesAdaptiveVault(r)||roomHasVaultCanopy(neighbor)||roomUsesAdaptiveVault(neighbor);
   if(sectorDoorHeaderVisible && (int)i==portalDoor->room &&
      std::isfinite(apertureTop) && apertureTop<std::min(r.ceil,neighbor.ceil)-.025){
    constexpr int maxHeaderSegments=24;
    const double doorSpan=std::sqrt(sector::len2(wall.b-wall.a));
    if(!std::isfinite(doorSpan)||doorSpan<.02)continue;
    const int pieces=vaultedDoor?std::clamp(int(std::ceil(doorSpan/.35)),4,maxHeaderSegments):1;
    for(int piece=0;piece<pieces;++piece){
     const double invPieces=1.0/double(pieces);
     const double t0=piece*invPieces,t1=(piece+1)*invPieces;
     const sector::V p0=wall.a+(wall.b-wall.a)*t0;
     const sector::V p1=wall.a+(wall.b-wall.a)*t1;
     if(!std::isfinite(p0.x)||!std::isfinite(p0.y)||!std::isfinite(p1.x)||!std::isfinite(p1.y))continue;
     if(sector::len2(p1-p0)<1e-12)continue;
     // Use both sides of the portal: a single shared spandrel owner must
     // cover the lower roof boundary, not leave a slit at the neighbor.
     // v2.59.335: fill upper portal spandrel to the higher of the two
     // roof profiles; the lower choice left a triangular upper band.
     // Bottom remains at apertureTop, preserving doorway clearance.
     const double roof0=std::max(vaultBoundaryElevation(r,p0),vaultBoundaryElevation(neighbor,p0));
     const double roof1=std::max(vaultBoundaryElevation(r,p1),vaultBoundaryElevation(neighbor,p1));
     const double sharedCeiling=std::min(r.ceil,neighbor.ceil);
     if(!std::isfinite(roof0)||!std::isfinite(roof1)||!std::isfinite(sharedCeiling))continue;
     if(sharedCeiling<apertureTop)continue;
     const double top0=vaultedDoor?std::clamp(roof0,apertureTop,sharedCeiling):sharedCeiling;
     const double top1=vaultedDoor?std::clamp(roof1,apertureTop,sharedCeiling):sharedCeiling;
     if(std::max(top0,top1)>apertureTop+.01){
      // v2.59.97: bound each spandrel course to its actual curved roof profile.
      // Never emit the former single tall portal-spanning face. The top course
      // terminates at the sampled roof, and all courses remain above the door.
      constexpr double nominalCourseHeight=.52;
      const double courseHeight=std::max(.1,nominalCourseHeight);
      const int courses=std::max(1,int(std::ceil((std::max(top0,top1)-apertureTop)/courseHeight)));
      for(int course=0;course<courses;++course){
       const double low=apertureTop+course*courseHeight;
       const double hi=low+courseHeight;
       // Keep course bottoms on their nominal horizontal mortar line.
       // Clamping the bottom to the roof created a diagonal lower edge
       // when one endpoint ran out of headroom, producing a wedge that
       // could fold over the adjacent portal masonry.
       const double bottom0=low,bottom1=low;
       const double cap0=std::min(top0,hi),cap1=std::min(top1,hi);
       // Avoid submitting a triangular, zero-height course as a four-corner
       // wall. Split at the roof/course intersection so the masonry stops
       // exactly at the sloped vault profile instead of folding across it.
       const double h0=cap0-bottom0,h1=cap1-bottom1;
       if(!std::isfinite(h0)||!std::isfinite(h1))continue;
       if(h0>.015 && h1>.015){
        wallQuad(p0,p1,bottom0,bottom1,cap0,cap1,6,art);
       }else if(std::max(h0,h1)>.015){
        // Clip the segment at the height threshold; a collapsed corner
        // must not create a full-width spandrel face.
        const double fraction=std::clamp((.015-h0)/(h1-h0),0.0,1.0);
        const sector::V cut=p0+(p1-p0)*fraction;
        const double cutBottom=bottom0+(bottom1-bottom0)*fraction;
        const double cutTop=cap0+(cap1-cap0)*fraction;
        if(h0>.015 && fraction>1e-5)
         wallQuad(p0,cut,bottom0,cutBottom,cap0,cutTop,6,art);
        else if(h1>.015 && fraction<1.0-1e-5)
         wallQuad(cut,p1,cutBottom,bottom1,cutTop,cap1,6,art);
       }
      }
     }
    }
   }
   // Portal frame is permanent and is never attached to the moving door leaf.
   const auto edge=wall.b-wall.a;const double span=std::sqrt(sector::len2(edge));
   if((int)i==portalDoor->room && span>.5 && std::isfinite(apertureTop) && apertureTop>floor+.2){
    const double frameWidth=std::min(span*.24,std::clamp(span*.035,.015,.095));
    const auto offset=edge*(frameWidth/span);
    // Follow the actual shared floor profile at each frame endpoint. The
    // doorway's conservative clearance floor remains unchanged, but the
    // stone jambs must not extend below the visible local floor or create
    // buried wedges on sloped cathedral thresholds.
    const auto sharedFloorAt=[&](sector::V p){
     return std::max({r.floorAt(p),neighbor.floorAt(p),wall.sill});
    };
    const sector::V leftInner=wall.a+offset,rightInner=wall.b-offset;
    const double leftOuterFloor=sharedFloorAt(wall.a);
    const double leftInnerFloor=sharedFloorAt(leftInner);
    const double rightInnerFloor=sharedFloorAt(rightInner);
    const double rightOuterFloor=sharedFloorAt(wall.b);
    if(std::isfinite(leftOuterFloor)&&std::isfinite(leftInnerFloor) &&
       std::max(leftOuterFloor,leftInnerFloor)<apertureTop-.01)
     wallQuad(wall.a,leftInner,leftOuterFloor,leftInnerFloor,apertureTop,apertureTop,vaultedDoor?6:1,art);
    if(std::isfinite(rightInnerFloor)&&std::isfinite(rightOuterFloor) &&
       std::max(rightInnerFloor,rightOuterFloor)<apertureTop-.01)
     wallQuad(rightInner,wall.b,rightInnerFloor,rightOuterFloor,apertureTop,apertureTop,vaultedDoor?6:1,art);
    // v2.168: the former 11cm lintel was placed BELOW apertureTop and
    // physically obscured the top of the open doorway. Keep the full
    // aperture clear and submit exactly one bounded stone archivolt ABOVE it.
    // Both rooms' ceilings bound the course; do not create a full-width
    // strip for full-height portals or rooms with no actual spandrel.
    const double sharedRoof=std::min(r.ceil,neighbor.ceil);
    if(std::isfinite(sharedRoof) && std::isfinite(apertureTop) &&
       sharedRoof>apertureTop+.035){
     const double corniceTop=std::min(apertureTop+(vaultedDoor?.12:.09),sharedRoof-.01);
     if(corniceTop>apertureTop+.02)
      wallQuad(wall.a,wall.b,apertureTop,apertureTop,corniceTop,corniceTop,6,art);
    }
   }
   continue;
  }

// v2.36: cap the space above adjacent vaulted rooms at their shared
// portal boundary. This is an upper masonry spandrel, not a door panel.
// A single owner avoids coincident faces and depth fighting.
// v2.85: vaulted seams use the same validated portal as the main wall.
// v2.343: mixed vaulted/flat portal spandrels belong to the vaulted
// room, regardless of numeric room ID. Vault/vault seams retain the
// single lower-ID owner. This must agree with the mixed-roof patch owner.
if(hasValidPortalNeighbor){
 const auto& other=w.rooms[resolvedWallNeighbor];
 const auto pointsCoincide=[](sector::V x,sector::V y){
  return std::isfinite(x.x)&&std::isfinite(x.y)&&
         std::isfinite(y.x)&&std::isfinite(y.y)&&
         sector::len2(x-y)<=.04*.04;
 };
 const auto reciprocalIt=std::find_if(other.walls.begin(),other.walls.end(),
  [&](const auto& back){
   if(back.neighbor!=int(i) && back.neighbor!=-1)return false;
   // v2.346: A coincident wall without a reciprocal room reference is
  // not proof of a shared physical portal. In procedural rooms a solid
  // backing wall can occupy the same edge. Never construct masonry over
  // that wall's aperture using a neighbor=-1 placeholder.
  if(back.neighbor!=int(i))return false;
  return (pointsCoincide(back.a,wall.b)&&pointsCoincide(back.b,wall.a))||
          (pointsCoincide(back.a,wall.a)&&pointsCoincide(back.b,wall.b));
  });
 // v2.347: one reciprocal wall is required. An ambiguous coincident
 // pair must never claim portal-spandrel ownership; duplicate back walls
 // can otherwise create a slab over a legitimate passage.
 const auto reciprocalCount=std::count_if(other.walls.begin(),other.walls.end(),
  [&](const auto& back){
   return back.neighbor==int(i) &&
    ((pointsCoincide(back.a,wall.b)&&pointsCoincide(back.b,wall.a))||
     (pointsCoincide(back.a,wall.a)&&pointsCoincide(back.b,wall.b)));
  });
 const bool reciprocal=reciprocalCount==1;
 if(reciprocalCount>1 && sectorVaultSeamsVisible && sectorSolidWallsVisible)
  std::fprintf(stderr,
   "PORTAL_SPANDREL_AMBIGUOUS: room=%zu neighbor=%d matching_back_walls=%zu\n",
   i,resolvedWallNeighbor,static_cast<size_t>(reciprocalCount));
 if(!reciprocal && sectorVaultSeamsVisible && sectorSolidWallsVisible)
  std::fprintf(stderr,
   "PORTAL_SPANDREL_UNPAIRED: room=%zu neighbor=%d wall=(%.3f,%.3f)-(%.3f,%.3f) reason=no_exact_reciprocal\n",
   i,resolvedWallNeighbor,wall.a.x,wall.a.y,wall.b.x,wall.b.y);
 // v2.184: Keep the validated reciprocal wall available for its lintel.
 // The earlier any_of() discarded the matching iterator, causing MSVC C2065.
 // v2.73: F13 must suppress upper wall masonry as well as lower backing.
 // Previously these seams remained visible, hiding the true wall-pass source
 // of green patches during isolation captures.
 // v2.59.303: mixed vault/ordinary-ceiling portals previously skipped the
 // upper seam entirely. A vaulted boundary often springs below the adjacent
 // flat ceiling, exposing a rectangular dark band over the portal. Preserve
 // the existing vault/vault path and close ONLY the upper transition for
 // indoor mixed-ownership pairs; the walkable aperture remains unchanged.
 const bool thisVault=roomHasVaultCanopy(r)||roomUsesAdaptiveVault(r);
 const bool otherVault=roomHasVaultCanopy(other)||roomUsesAdaptiveVault(other);
 const bool mixedRoofOwnership=thisVault!=otherVault;
 const bool ownsPortalSpandrel=mixedRoofOwnership ? thisVault : int(i)<resolvedWallNeighbor;
 // v2.386: Trace *every* candidate's ownership decision, including
 // those that never enter the seam builder. Previous diagnostics only
 // described accepted owners and could not explain zero transitions.
 // The bounds are reported in world units to correlate with screenshots.
 if(verbosePortalAudit() && sectorVaultSeamsVisible && sectorSolidWallsVisible &&
    sectorArchitectureDiagnostic!=2){
  const double portalSharedCeiling=std::min(r.ceil,other.ceil);
  const double roof0=thisVault?vaultBoundaryElevation(r,wall.a):r.ceil;
  const double roof1=thisVault?vaultBoundaryElevation(r,wall.b):r.ceil;
  const double roof2=otherVault?vaultBoundaryElevation(other,wall.a):other.ceil;
  const double roof3=otherVault?vaultBoundaryElevation(other,wall.b):other.ceil;
  const double portalRoofTop=std::max({r.ceil,other.ceil,roof0,roof1,roof2,roof3});
  const bool fullHeightPair=reciprocal && wall.lintel<=0.0 &&
                            reciprocalIt->lintel<=0.0;
  const double openingTop=fullHeightPair?portalSharedCeiling:
    (reciprocal?std::max(wall.lintel,reciprocalIt->lintel):wall.lintel);
  const char* exclusion=!reciprocal?"unpaired":
    (r.outdoor||other.outdoor)?"outdoor":
    !(thisVault||otherVault)?"no_vault":
    !ownsPortalSpandrel?"non_owner":"candidate_owner";
  std::fprintf(stderr,
   "PORTAL_SPANDREL_COVERAGE: room=%zu neighbor=%d owner=%d "
   "reciprocal_count=%zu vaulted_a=%d vaulted_b=%d mixed=%d "
   "full_height=%d opening_top=%.3f shared_ceil=%.3f roof_top=%.3f "
   "potential_upper_height=%.3f reason=%s "
   "edge=(%.3f,%.3f)-(%.3f,%.3f)\n",
   i,resolvedWallNeighbor,ownsPortalSpandrel?1:0,
   static_cast<size_t>(reciprocalCount),thisVault?1:0,otherVault?1:0,
   mixedRoofOwnership?1:0,fullHeightPair?1:0,openingTop,
   portalSharedCeiling,portalRoofTop,portalRoofTop-openingTop,
   exclusion,wall.a.x,wall.a.y,wall.b.x,wall.b.y);
 }
 // Tolerated lintel differences protect the higher opening on either side;
 // choosing the lower lintel would insert a stone lip into that aperture.
 // The two sides must agree on the aperture before placing masonry.
 // Never infer a closed upper wall from inconsistent door headers/sills.
 const bool matchingPortalEnvelope=reciprocal &&
  std::isfinite(wall.lintel) && std::isfinite(reciprocalIt->lintel) &&
  std::isfinite(wall.sill) && std::isfinite(reciprocalIt->sill) &&
  std::abs(wall.sill-reciprocalIt->sill)<=.04 &&
  ((wall.lintel<=0.0 && reciprocalIt->lintel<=0.0) ||
   (wall.lintel>0.0 && reciprocalIt->lintel>0.0 &&
    std::abs(wall.lintel-reciprocalIt->lintel)<=.04));
 if(reciprocal && !matchingPortalEnvelope && sectorVaultSeamsVisible && sectorSolidWallsVisible)
  std::fprintf(stderr,
   "PORTAL_SPANDREL_ENVELOPE_MISMATCH: room=%zu neighbor=%d lintels=%.3f/%.3f sills=%.3f/%.3f\n",
   i,resolvedWallNeighbor,wall.lintel,reciprocalIt->lintel,wall.sill,reciprocalIt->sill);
 // v2.387: The capture shows flat/flat reciprocal full-height portals
 // with unequal ceiling elevations, but the vault-only spandrel branch
 // excluded them as "no_vault". That leaves a rectangular upper boundary
 // with no dedicated structural infill. Close ONLY the difference between
 // the two flat ceilings; the shared-height passage stays fully open.
 // Do not create a cap for mismatched/ambiguous portals or outdoor edges.
 if(reciprocal && matchingPortalEnvelope &&
    sectorVaultSeamsVisible && sectorSolidWallsVisible &&
    sectorArchitectureDiagnostic!=2 && !r.outdoor && !other.outdoor &&
    !thisVault && !otherVault){
  const double lowerCeiling=std::min(r.ceil,other.ceil);
  const double upperCeiling=std::max(r.ceil,other.ceil);
  const bool fullHeightFlatPortal=wall.lintel<=0.0 &&
   reciprocalIt->lintel<=0.0;
  const double openingTop=fullHeightFlatPortal ? lowerCeiling :
   std::max(wall.lintel,reciprocalIt->lintel);
  // The upper infill only belongs above the shared ceiling.
  // Explicit-lintel masonry below it remains the normal wall pass's job.
  const double masonryBottom=std::max(lowerCeiling,openingTop);
  // A full-height portal has no explicit lintel. The infill is only
  // the difference between the two flat ceiling elevations, never
  // the shared walkable aperture.
  const double infillHeight=upperCeiling-masonryBottom;
  // v2.391: Reject malformed ceiling envelopes before emitting any
  // geometry. In particular, a nonfinite or inverted room ceiling can
  // otherwise escape the ownership comparison and reach the wall mesh.
  const bool validFlatEnvelope=std::isfinite(r.ceil) &&
   std::isfinite(other.ceil) && std::isfinite(r.floor) &&
   std::isfinite(other.floor) && r.ceil>r.floor+.05 &&
   other.ceil>other.floor+.05 &&
   std::isfinite(lowerCeiling) && std::isfinite(openingTop) &&
   openingTop>=std::max(r.floor,other.floor)-.04;
  // Only the lower-ceiling side needs this infill. A wall submitted
  // from the taller room can be coplanar with the short room's ceiling
  // backing and obscure existing Gothic detailing at that boundary.
  // Strict lower-ceiling ownership avoids two owners at equal heights.
  // A deterministic room-index fallback documents the equal-height case,
  // although its zero-height infill is intentionally never emitted.
  const bool ownsLowerFlatCeiling=(r.ceil<other.ceil-.000001) ||
   (std::abs(r.ceil-other.ceil)<=.000001 && int(i)<resolvedWallNeighbor);
  if(validFlatEnvelope && ownsLowerFlatCeiling &&
     std::isfinite(masonryBottom)&&std::isfinite(upperCeiling) &&
     std::isfinite(infillHeight) && infillHeight>.025 &&
     std::isfinite(wall.a.x)&&std::isfinite(wall.a.y)&&
     std::isfinite(wall.b.x)&&std::isfinite(wall.b.y)&&
     sector::len2(wall.b-wall.a)>1e-8){
   wallQuad(wall.a,wall.b,masonryBottom,masonryBottom,
            upperCeiling,upperCeiling,wall.material,art);
   if(verbosePortalAudit()) std::fprintf(stderr,
    "PORTAL_FLAT_CEILING_INFILL: room=%zu neighbor=%d bottom=%.3f top=%.3f height=%.3f\n",
    i,resolvedWallNeighbor,masonryBottom,upperCeiling,infillHeight);
  }
 }
 if(ownsPortalSpandrel && sectorVaultSeamsVisible && sectorSolidWallsVisible &&
    sectorArchitectureDiagnostic!=2 && matchingPortalEnvelope && !r.outdoor && !other.outdoor &&
    (thisVault||otherVault)){
  const auto a=wall.a,b=wall.b;
  // Segment the shared boundary to follow the existing curved vault profile.
  // No geometry is emitted beyond the shared ceiling or outside the edge.
  // v2.59.304: the old spandrel stopped at the LOWER room ceiling.
  // When an adjacent ordinary ceiling is higher, that left a full-width
  // upper rectangular band unclosed. Extend the *mixed* masonry to the
  // higher room ceiling; keep the shared portal opening below the lower
  // ceiling unchanged. Vault/vault seams retain their previous upper bound.
  const double sharedCeiling=std::min(r.ceil,other.ceil);
  const double high=mixedRoofOwnership ? std::max(r.ceil,other.ceil) : sharedCeiling;
  if(verbosePortalAudit()) std::fprintf(stderr,
   "PORTAL_SPANDREL_OWNER: room=%zu neighbor=%d mixed=%d vaulted_owner=%d "
   "room_ceil=%.3f neighbor_ceil=%.3f shared_ceil=%.3f top=%.3f "
   "portal_lintel=%.3f reciprocal_lintel=%.3f\n",
   i,resolvedWallNeighbor,mixedRoofOwnership?1:0,thisVault?1:0,
   r.ceil,other.ceil,sharedCeiling,high,wall.lintel,reciprocalIt->lintel);
  // v2.87: invalid ceiling/floor coordinates must never reach the
  // tessellator or be converted into an unbounded segment count.
  if(!std::isfinite(high)||!std::isfinite(r.floor)||!std::isfinite(other.floor))continue;
  // Suppress inverted or nearly zero-height seam patches.
  if(high<=std::max(r.floor,other.floor)+.05)continue;
  // Architectural Renaissance: finer curvature sampling reduces diagonal
  // interpolation wedges between independently curved roof envelopes.
  // v2.87: adapt curvature tessellation to the physical edge length.
  // A fixed 64 segments on every portal caused excessive wall submissions
  // for short doorways, while long cathedral spans received the same budget.
  // Keep a minimum for curved vaults and a bounded maximum for performance.
  const double seamLength=std::sqrt(sector::len2(b-a));
  if(!std::isfinite(seamLength) || seamLength<=1e-6)continue;
  const int segments=std::clamp(static_cast<int>(std::ceil(seamLength*8.0)),16,96);
  unsigned spandrelFaces=0;
  unsigned spandrelClipped=0;
  unsigned spandrelZeroHeight=0;
  unsigned spandrelBelowOpeningRejected=0;
  unsigned spandrelInvalidRejected=0;
  unsigned spandrelEligibleIntervals=0;
  unsigned spandrelFullySubmergedIntervals=0;
  double spandrelMinZ=std::numeric_limits<double>::infinity();
  double spandrelMaxZ=-std::numeric_limits<double>::infinity();
  for(int k=0;k<segments;++k){
   const double t0=double(k)/segments,t1=double(k+1)/segments;
   const sector::V p0=a+(b-a)*t0,p1=a+(b-a)*t1;
   // For mixed ownership the flat neighbor is at r.ceil; max() would
   // collapse the spandrel to zero height and leave the upper slit open.
   // The lower boundary is the actual vaulted roof springline.
   // A mixed seam must not descend into the walkable aperture. The
   // vaulted springline is sampled from the vault-owning room only.
   // v2.59.319: the ordinary room's ceiling is a real opaque boundary.
   // The earlier mixed-vault seam started only at the vaulted springline;
   // when that springline was ABOVE the lower ordinary ceiling, the entire
   // intervening vertical band remained open. Seal from the lower of the
   // ordinary ceiling and vault springline, never from the walkable floor.
   // Retain the existing vault/vault profile and single-wall ownership.
   const double ordinaryCeiling=thisVault?other.ceil:r.ceil;
   // v2.59.324: When two curved vaults meet at different heights, the
   // old max() began the upper masonry at the HIGHER roof, leaving the
   // wedge between the lower and higher roof profiles completely open.
   // Use the LOWER roof boundary, then bridge up to the shared ceiling.
   // This only affects reciprocal indoor portal seams, above the roof
   // clearance envelope; door aperture geometry remains unchanged.
   const double z0=mixedRoofOwnership ? std::min(ordinaryCeiling,vaultBoundaryElevation(thisVault?r:other,p0))
                                       :std::min(vaultBoundaryElevation(r,p0),vaultBoundaryElevation(other,p0));
   const double z1=mixedRoofOwnership ? std::min(ordinaryCeiling,vaultBoundaryElevation(thisVault?r:other,p1))
                                       :std::min(vaultBoundaryElevation(r,p1),vaultBoundaryElevation(other,p1));
   // v2.348: A curved roof may rise ABOVE its room's nominal ceiling.
   // The previous flat high=max(room.ceil,other.ceil) cut the spandrel
   // short of that roof and could leave an upper dark strip. Use the
   // actual vault profile as the segment's upper envelope, while keeping
   // the full-height portal protection below the shared ceiling.
   const auto upperAt=[&](sector::V point){
    const double roofA=thisVault?vaultBoundaryElevation(r,point):r.ceil;
    const double roofB=otherVault?vaultBoundaryElevation(other,point):other.ceil;
    return std::max({r.ceil,other.ceil,roofA,roofB});
   };
   // v2.72: clip partially collapsed roof seams before wallQuad.
   // Both curvature paths use the same geometry, preventing folded faces.
   // v2.159: The seam belongs to the roof, not the doorway. A low
   // curved springline or a higher flat neighbor formerly let the seam
   // descend into the walkable portal and appear as a giant opaque slab.
   // Respect the actual reciprocal portal lintels; full-height openings
   // cannot acquire a new masonry barrier below the lower ceiling.
   // v2.367: A full-height portal uses a non-positive lintel sentinel.
   // Protect its entire opening up to the LOWER ceiling. For explicit
   // lintels, keep the matching reciprocal lintel as the opening top.
   // Floor elevation can vary along a sloped cathedral portal: sample
   // both rooms at the actual seam midpoint rather than using the room
   // base floors, which can misclassify the protected aperture.
   const sector::V seamMid=(p0+p1)*.5;
   const double seamFloor=std::max(r.floorAt(seamMid),other.floorAt(seamMid));
   const bool fullHeightSeam=wall.lintel<=0.0 && reciprocalIt->lintel<=0.0;
   const double portalTop=fullHeightSeam?sharedCeiling:
                          std::max(wall.lintel,reciprocalIt->lintel);
   const double seamLowerBound=std::max(seamFloor,portalTop);
   // v2.368: use the actual curved roof envelope, not nominal ceilings.
   // A vault can rise above both room ceiling values.
   const sector::V seamMidpoint=(p0+p1)*.5;
   const double actualSeamTop=
    std::max({upperAt(p0),upperAt(seamMidpoint),upperAt(p1)});
   if(!std::isfinite(seamLowerBound) || !std::isfinite(actualSeamTop) ||
      seamLowerBound>=actualSeamTop-.015){
    // v2.385: A portal with no valid upper masonry is NOT automatically
    // a missing wall. Record its actual opening and roof envelope before
    // excluding it, so captures can distinguish intentionally open
    // full-height passages from collapsed or incorrectly classified ones.
    std::fprintf(stderr,
     "PORTAL_SPANDREL_ENVELOPE_SKIP: room=%zu neighbor=%d full_height=%d "
     "opening_top=%.3f seam_floor=%.3f roof_top=%.3f "
     "clearance=%.3f reason=%s\n",
     i,resolvedWallNeighbor,fullHeightSeam?1:0,portalTop,seamFloor,
     actualSeamTop,actualSeamTop-seamLowerBound,
     !std::isfinite(seamLowerBound)||!std::isfinite(actualSeamTop)?
      "nonfinite":"no_upper_masonry");
    ++spandrelBelowOpeningRejected;continue;
   }
   // v2.382: share the exact lower curved roof profile with the seam
   // clipper, not just the adaptive subdivision stage.
   const auto lowerAt=[&](sector::V point){
    return mixedRoofOwnership ?
     std::min(ordinaryCeiling,vaultBoundaryElevation(thisVault?r:other,point)) :
     std::min(vaultBoundaryElevation(r,point),vaultBoundaryElevation(other,point));
   };
   const auto emitSeam=[&](sector::V q0,sector::V q1,double zLeft,double zRight){
    const double topLeft=upperAt(q0);
    const double topRight=upperAt(q1);
    const double localHigh=std::max(topLeft,topRight);
    if(!std::isfinite(zLeft)||!std::isfinite(zRight)||!std::isfinite(localHigh) ||
       !std::isfinite(topLeft)||!std::isfinite(topRight) ||
       !std::isfinite(q0.x)||!std::isfinite(q0.y)||
       !std::isfinite(q1.x)||!std::isfinite(q1.y)){
     ++spandrelInvalidRejected;return;
    }
    // A full-height portal is a real view into the neighboring room.
    // Its protected interval must never be mistaken for missing masonry.
    if(seamLowerBound>=std::max(topLeft,topRight)-.015){
     ++spandrelBelowOpeningRejected;++spandrelClipped;return;
    }
    // v2.375: At a steep vault shoulder, one endpoint can lie BELOW
    // the protected doorway top while the other is above it. std::clamp
    // requires lower<=upper: the old call violated that precondition,
    // potentially emitting an inverted quad at the opening edge.
    // Collapse the submerged endpoint and let the existing curved
    // clearance bisection trim the face to the valid roof interval.
    const double left=std::min(topLeft,std::max(lowerAt(q0),seamLowerBound));
    const double right=std::min(topRight,std::max(lowerAt(q1),seamLowerBound));
    constexpr double minHeight=.015;
    const double h0=topLeft-left,h1=topRight-right;
    if(std::max(h0,h1)<=minHeight){++spandrelClipped;++spandrelZeroHeight;return;}
    sector::V c0=q0,c1=q1;
    double b0=left,b1=right;
    if(h0<=minHeight || h1<=minHeight){
     // v2.349: clip against the *local* sloping top envelope. Using
     // the old constant `high` when topLeft != topRight could create
     // an inverted face or a false stone triangle across the portal.
     // v2.350: the roof is curved, so a linear height interpolation
     // does not reliably locate the 15 mm cutoff. Bisect the *actual*
     // local roof-to-bottom clearance instead. This prevents clipped
     // wedges and dropped seam faces at steep Gothic vault shoulders.
     const auto clearanceAt=[&](double t){
      const sector::V point=q0+(q1-q0)*t;
      // Keep the lower edge above the aperture even when an endpoint
      // was submerged. The old interpolation could dip below the
      // opening and paint a triangular masonry flap across the door.
      const double bottom=std::max(seamLowerBound,lowerAt(point));
      const double top=upperAt(point);
      return top-bottom;
     };
     double lo=0.0,hi=1.0;
     const bool leftIsValid=h0>minHeight;
     for(int iteration=0;iteration<24;++iteration){
      const double mid=(lo+hi)*.5;
      const double clearance=clearanceAt(mid);
      if(!std::isfinite(clearance)){++spandrelInvalidRejected;return;}
      if((clearance>minHeight)==leftIsValid)lo=mid;
      else hi=mid;
     }
     const double fraction=(lo+hi)*.5;
     const sector::V cut=q0+(q1-q0)*fraction;
     const double cutBottom=std::max(seamLowerBound,lowerAt(cut));
     if(!std::isfinite(cutBottom)){
      ++spandrelInvalidRejected;return;
     }
     if(leftIsValid){c1=cut;b1=cutBottom;}
     else {c0=cut;b0=cutBottom;}
     ++spandrelClipped;
    }
    const sector::V edge=c1-c0;
    const double edgeLen=std::sqrt(sector::len2(edge));
    if(!(edgeLen>1e-6))return;
    // The seam is structural masonry, not the neighboring wall's
    // potentially unrelated procedural material. Use the same basalt
    // masonry class as the adjacent mixed-roof infill.
    const int seamMaterial=mixedRoofOwnership ? 6 : wall.material;
    // The top must be evaluated at the clipped endpoints too; otherwise
    // the cut point inherits the old segment's top and creates a wedge.
    const double renderTop0=upperAt(c0);
    const double renderTop1=upperAt(c1);
    if(!std::isfinite(renderTop0)||!std::isfinite(renderTop1) ||
       renderTop0-b0<minHeight-.002 || renderTop1-b1<minHeight-.002){
     ++spandrelInvalidRejected;return;
    }
    // Chords can sit above the lower roof or below the upper roof between
    // vertices, exposing a slit even when every interval emitted a face.
    b0=cathedral::seamBottom(b0,seamLowerBound);
    b1=cathedral::seamBottom(b1,seamLowerBound);
    double sealedTop0=renderTop0+cathedral::solidSeamOverlap;
    double sealedTop1=renderTop1+cathedral::solidSeamOverlap;
    cathedral::SeamFit fit;
    // Fit every verification station, including the intervening odd samples.
    for(int sample=0;sample<=32;++sample){
     const double t=double(sample)/32;
     const auto point=c0+(c1-c0)*t;
     if(!fit.include(t,lowerAt(point),upperAt(point),b0,b1,sealedTop0,sealedTop1)){
      ++spandrelInvalidRejected;return;
     }
    }
    b0=std::max(seamLowerBound,b0-fit.lowerDrop);
    b1=std::max(seamLowerBound,b1-fit.lowerDrop);
    sealedTop0+=fit.upperLift;
    sealedTop1+=fit.upperLift;
    for(int sample=0;sample<=32;++sample){
     const double t=double(sample)/32;
     const auto point=c0+(c1-c0)*t;
     if(!cathedral::roofWallContinuous(lowerAt(point),upperAt(point),seamLowerBound,
                                      b0+(b1-b0)*t,sealedTop0+(sealedTop1-sealedTop0)*t)){
      std::fprintf(stderr,
       "ROOF_WALL_SEAM_GAP: room=%zu neighbor=%d sample=%d x=%.6f y=%.6f\n",
       i,resolvedWallNeighbor,sample,point.x,point.y);
     }
    }
    wallQuad(c0,c1,b0,b1,sealedTop0,sealedTop1,seamMaterial,art);
    const sector::V nudge={-edge.y*(.006/edgeLen),edge.x*(.006/edgeLen)};
    wallQuad(c1+nudge,c0+nudge,b1,b0,sealedTop1,sealedTop0,seamMaterial,art);
    ++spandrelFaces;
    spandrelMinZ=std::min(spandrelMinZ,std::min(b0,b1));
    spandrelMaxZ=std::max(spandrelMaxZ,localHigh);
   };
   const sector::V pm=a+(b-a)*((t0+t1)*.5);
   const double zm=mixedRoofOwnership ? std::min(ordinaryCeiling,vaultBoundaryElevation(thisVault?r:other,pm))
                                       :std::min(vaultBoundaryElevation(r,pm),vaultBoundaryElevation(other,pm));
   const double topMid=upperAt(pm);
   const double topCurveError=std::isfinite(topMid) ?
    std::abs(topMid-(upperAt(p0)+upperAt(p1))*.5) : 0.0;
   // v2.376: Midpoint-only curvature tests miss a pair of opposing
   // quarter-span bends that cancel at the midpoint. Those long quads
   // can leave dark wedges at Gothic roof / doorway junctions.
   // Sample quarter points on BOTH the lower and upper envelopes and
   // subdivide each half independently when its own error is visible.

   const sector::V quarterLeft=p0+(pm-p0)*.5;
   const sector::V quarterRight=pm+(p1-pm)*.5;
   const double zQuarterLeft=lowerAt(quarterLeft);
   const double zQuarterRight=lowerAt(quarterRight);
   const double topQuarterLeft=upperAt(quarterLeft);
   const double topQuarterRight=upperAt(quarterRight);
   const bool validSamples=std::isfinite(zm)&&std::isfinite(zQuarterLeft)&&
    std::isfinite(zQuarterRight)&&std::isfinite(topMid)&&
    std::isfinite(topQuarterLeft)&&std::isfinite(topQuarterRight);
   if(!validSamples){++spandrelInvalidRejected;continue;}
   // v2.384: distinguish an actually submerged roof interval from a
   // structural interval for which we fail to submit any masonry.
   const double intervalClearance=std::max({
    upperAt(p0)-std::max(seamLowerBound,z0),
    topMid-std::max(seamLowerBound,zm),
    upperAt(p1)-std::max(seamLowerBound,z1)});
   if(intervalClearance>.015)++spandrelEligibleIntervals;
   else ++spandrelFullySubmergedIntervals;
   const bool splitLeft=std::abs(zQuarterLeft-(z0+zm)*.5)>.012 ||
    std::abs(topQuarterLeft-(upperAt(p0)+topMid)*.5)>.012;
   const bool splitRight=std::abs(zQuarterRight-(zm+z1)*.5)>.012 ||
    std::abs(topQuarterRight-(topMid+upperAt(p1))*.5)>.012;
   // v2.377: A quarter-profile check can still hide a sharp local
   // Gothic rib near an eighth-span point. Adaptively subdivide each
   // interval against BOTH roof envelopes before emitting a face.
   // Bounded depth (11 including aperture-edge refinement) prevents runaway geometry.
   const auto emitAdaptive=[&](auto&& self,sector::V a0,sector::V a1,
                                double low0,double low1,int depth)->void{
    const sector::V mid=(a0+a1)*.5;
    const double midLow=lowerAt(mid);
    const double high0=upperAt(a0),high1=upperAt(a1),midHigh=upperAt(mid);
    if(!std::isfinite(midLow)||!std::isfinite(midHigh)||
       !std::isfinite(high0)||!std::isfinite(high1)){
     ++spandrelInvalidRejected;return;
    }
    const double lowError=std::abs(midLow-(low0+low1)*.5);
    const double highError=std::abs(midHigh-(high0+high1)*.5);
    // v2.379: split where the actual roof clearance crosses the protected
    // doorway aperture, even if curvature and span alone look acceptable.
    constexpr double protectedClearance=.015;
    const auto clearanceAtSample=[&](double roof,double lower){
     return roof-std::max(seamLowerBound,lower);
    };
    const double clearance0=clearanceAtSample(high0,low0);
    const double clearance1=clearanceAtSample(high1,low1);
    const double clearanceMid=clearanceAtSample(midHigh,midLow);
    const bool valid0=clearance0>protectedClearance;
    const bool valid1=clearance1>protectedClearance;
    const bool validMid=clearanceMid>protectedClearance;
    const bool apertureCrossing=(valid0!=validMid)||(validMid!=valid1);
    // v2.383: Endpoint/midpoint clearance can all be positive while a
    // Gothic roof valley at either quarter point dips into the opening.
    // Measure both quarters before accepting a wall face.
    const sector::V quarter0=(a0+mid)*.5;
    const sector::V quarter1=(mid+a1)*.5;
    const double lowQuarter0=lowerAt(quarter0);
    const double lowQuarter1=lowerAt(quarter1);
    const double highQuarter0=upperAt(quarter0);
    const double highQuarter1=upperAt(quarter1);
    if(!std::isfinite(lowQuarter0)||!std::isfinite(lowQuarter1)||
       !std::isfinite(highQuarter0)||!std::isfinite(highQuarter1)){
     ++spandrelInvalidRejected;return;
    }
    const bool validQuarter0=
     clearanceAtSample(highQuarter0,lowQuarter0)>protectedClearance;
    const bool validQuarter1=
     clearanceAtSample(highQuarter1,lowQuarter1)>protectedClearance;
    const bool quarterApertureCrossing=
     (valid0!=validQuarter0)||(validQuarter0!=validMid)||
     (validMid!=validQuarter1)||(validQuarter1!=valid1);
    // v2.378: Even an almost-flat portal span needs a bounded length.
    // Long wall quads can bridge short roof/door features while the
    // midpoint curvature remains under the old 12 mm threshold.
    // Keep the subdivision finite and avoid zero-length recursion.
    const double spanSquared=sector::len2(a1-a0);
    if(!std::isfinite(spanSquared)){
     ++spandrelInvalidRejected;return;
    }
    constexpr double maxPortalSpan=.75;
    constexpr double maxProfileDeviation=.006;
    if(depth<8 && spanSquared>1e-12 &&
       (spanSquared>maxPortalSpan*maxPortalSpan ||
        lowError>maxProfileDeviation || highError>maxProfileDeviation ||
        std::abs(lowQuarter0-(low0+midLow)*.5)>maxProfileDeviation ||
        std::abs(lowQuarter1-(midLow+low1)*.5)>maxProfileDeviation ||
        std::abs(highQuarter0-(high0+midHigh)*.5)>maxProfileDeviation ||
        std::abs(highQuarter1-(midHigh+high1)*.5)>maxProfileDeviation ||
        apertureCrossing || quarterApertureCrossing)){
     self(self,a0,mid,low0,midLow,depth+1);
     self(self,mid,a1,midLow,low1,depth+1);
    }else{
     // v2.381: Do not discard an entire narrow Gothic shoulder when
     // only one sample crosses the doorway. v2.380 rejected such
     // intervals wholesale, which could create dark rectangular gaps.
     // Refine the boundary up to three additional levels; emit only
     // spans whose endpoint AND midpoint clearance is valid.
     if(!valid0 || !validQuarter0 || !validMid ||
        !validQuarter1 || !valid1){
      if(depth<11 && spanSquared>1e-12 &&
         (valid0 || validQuarter0 || validMid ||
          validQuarter1 || valid1)){
       self(self,a0,mid,low0,midLow,depth+1);
       self(self,mid,a1,midLow,low1,depth+1);
      }else{
       ++spandrelBelowOpeningRejected;
      }
      return;
     }
     emitSeam(a0,a1,low0,low1);
    }
   };
   if(std::abs(zm-(z0+z1)*.5)>.012 || topCurveError>.012 ||
      splitLeft || splitRight){
    if(splitLeft){emitAdaptive(emitAdaptive,p0,quarterLeft,z0,zQuarterLeft,0);
                  emitAdaptive(emitAdaptive,quarterLeft,pm,zQuarterLeft,zm,0);}
    else emitAdaptive(emitAdaptive,p0,pm,z0,zm,0);
    if(splitRight){emitAdaptive(emitAdaptive,pm,quarterRight,zm,zQuarterRight,0);
                   emitAdaptive(emitAdaptive,quarterRight,p1,zQuarterRight,z1,0);}
    else emitAdaptive(emitAdaptive,pm,p1,zm,z1,0);
   }else{
    emitAdaptive(emitAdaptive,p0,p1,z0,z1,0);
   }
  }
  // A zero-face seam with eligible masonry is a distinct diagnostic
  // from an intentional full-height portal. Report it in the capture log.
  if(verbosePortalAudit() && spandrelEligibleIntervals>0 && spandrelFaces==0){
   std::fprintf(stderr,
    "PORTAL_SPANDREL_COVERAGE_WARNING: room=%zu neighbor=%d eligible=%u submerged=%u rejected=%u invalid=%u span=%.3f reason=no_masonry_faces\n",
    i,resolvedWallNeighbor,spandrelEligibleIntervals,
    spandrelFullySubmergedIntervals,spandrelBelowOpeningRejected,
    spandrelInvalidRejected,seamLength);
  }
  if(verbosePortalAudit()) std::fprintf(stderr,
   "PORTAL_SPANDREL_RESULT: room=%zu neighbor=%d mixed=%d faces=%u "
   "clipped=%u bottom=%.3f top=%.3f material=%d opening_top=%.3f "
   "protected_opening_top=%.3f shared_ceiling=%.3f "
   "full_height=%d aperture_owned=%d below_opening_rejected=%u invalid=%u "
   "zero_height=%u span_length=%.3f coverage_ratio=%.3f\n",
   i,resolvedWallNeighbor,mixedRoofOwnership?1:0,spandrelFaces,
   spandrelClipped,spandrelFaces?spandrelMinZ:0.0,
   spandrelFaces?spandrelMaxZ:0.0,
   mixedRoofOwnership?6:wall.material,
   std::max(wall.lintel,reciprocalIt->lintel),
   std::max(wall.lintel,reciprocalIt->lintel)>std::max(r.floor,other.floor)+.1 ?
    std::max(wall.lintel,reciprocalIt->lintel) : sharedCeiling,
   sharedCeiling,
   std::max(wall.lintel,reciprocalIt->lintel)<=std::max(r.floor,other.floor)+.1 ? 1 : 0,
   1,spandrelBelowOpeningRejected,spandrelInvalidRejected,
   spandrelZeroHeight,seamLength,
   segments>0?double(spandrelFaces)/double(segments):0.0);
 }
}
// v2.59.317: real upper portal masonry for unequal-height ordinary rooms.
// A portal aperture ends at the lower ceiling, but the taller neighboring
// interior still needs a depth-writing vertical boundary above that height.
// Earlier rendering submitted headers only below min(room.ceil,neighbor.ceil),
// leaving the height difference unowned when neither room had a vault.
// Vaulted transitions retain their existing curved spandrel path above.
if(hasValidPortalNeighbor &&
   int(i)<resolvedWallNeighbor && sectorSolidWallsVisible &&
   sectorArchitectureDiagnostic!=2){
 const auto& adjacent=w.rooms[resolvedWallNeighbor];
 // v2.80: a neighbor index alone is not evidence of a physical portal.
 // Only emit a height-difference cap when the other room owns a matching
 // edge. This prevents orphaned procedural links from painting a floating
 // wall sheet across an unrelated cathedral opening.
 // v2.86: use the same 4 cm endpoint tolerance as the main portal
 // resolver. The previous 2 mm check rejected valid reciprocal edges
 // after procedural vertex rounding, leaving missing upper masonry.
 const auto samePoint=[](sector::V p,sector::V q){
  return std::isfinite(p.x)&&std::isfinite(p.y)&&
         std::isfinite(q.x)&&std::isfinite(q.y)&&
         sector::len2(p-q)<=.04*.04;
 };
 // Geometry must match even if the neighbor was resolved from a door.
 // v2.357: the flat-to-flat height-step renderer used to accept any
 // coincident wall with neighbor=-1, even when that wall was solid.
 // Require exactly one genuine reciprocal portal with matching aperture,
 // just like the vaulted spandrel and the solid-wall backing resolver.
 // Otherwise a tall full-width masonry sheet could appear across an
 // unrelated cathedral passage.
 size_t matchedPhysicalPortalCount=0;
 bool matchedPortalEnvelope=false;
 for(const auto& back:adjacent.walls){
  if(back.neighbor!=int(i))continue;
  if(!((samePoint(back.a,wall.a)&&samePoint(back.b,wall.b)) ||
       (samePoint(back.a,wall.b)&&samePoint(back.b,wall.a))))continue;
  ++matchedPhysicalPortalCount;
  matchedPortalEnvelope=std::isfinite(wall.sill)&&std::isfinite(back.sill)&&
   std::isfinite(wall.lintel)&&std::isfinite(back.lintel)&&
   std::abs(wall.sill-back.sill)<=.04 &&
   ((wall.lintel<=0.0 && back.lintel<=0.0) ||
    (wall.lintel>0.0 && back.lintel>0.0 &&
     std::abs(wall.lintel-back.lintel)<=.04));
 }
 const bool matchedPhysicalPortal=matchedPhysicalPortalCount==1 && matchedPortalEnvelope;
 // A positive lintel higher than the lower ceiling is not a physically
 // valid opening: the full-height step cap would overlap the doorway.
 // Keep such edges out of this geometry path and log the rejection.
 const double stepSharedCeiling=std::min(r.ceil,adjacent.ceil);
 // v2.366: A portal aperture must clear BOTH adjoining floors.
 // A full-height sentinel still requires positive shared headroom.
 const sector::V stepPortalMid=(wall.a+wall.b)*.5;
 const double stepSharedFloor=std::max(r.floorAt(stepPortalMid),
                                      adjacent.floorAt(stepPortalMid));
 const double stepOpeningTop=wall.lintel<=0.0?stepSharedCeiling:wall.lintel;
 const bool portalApertureFitsCeiling=std::isfinite(stepSharedCeiling) &&
   std::isfinite(stepSharedFloor) &&
   std::isfinite(wall.sill) && std::isfinite(wall.lintel) &&
   std::isfinite(stepOpeningTop) &&
   stepOpeningTop<=stepSharedCeiling+.04 &&
   stepOpeningTop>std::max(stepSharedFloor,wall.sill)+.01 &&
   wall.sill<=stepSharedCeiling+.04;
 if(matchedPhysicalPortal && !portalApertureFitsCeiling)
  std::fprintf(stderr,
   "FLAT_PORTAL_STEP_APERTURE_REJECTED: room=%zu neighbor=%d "
   "sill=%.3f lintel=%.3f shared_floor=%.3f shared_ceiling=%.3f\n",
   i,resolvedWallNeighbor,wall.sill,wall.lintel,stepSharedFloor,stepSharedCeiling);
 const bool eitherVault=roomHasVaultCanopy(r)||roomUsesAdaptiveVault(r)||
   roomHasVaultCanopy(adjacent)||roomUsesAdaptiveVault(adjacent);
 const double upperCeil=std::max(r.ceil,adjacent.ceil);
 const double lowerCeil=std::min(r.ceil,adjacent.ceil);
 if(!matchedPhysicalPortal && !eitherVault && !r.outdoor && !adjacent.outdoor &&
    upperCeil>lowerCeil+.015 && matchedPhysicalPortalCount>0)
  std::fprintf(stderr,
   "FLAT_PORTAL_STEP_REJECTED: room=%zu neighbor=%d matches=%zu envelope=%d\n",
   i,resolvedWallNeighbor,matchedPhysicalPortalCount,matchedPortalEnvelope?1:0);
 // A ceiling-step cap belongs to the solid-wall pass, not the decorative
 // architecture pass. Honour F13/wall isolation so a capture can attribute
 // the surface correctly and so diagnostic removal actually removes it.
 // v2.363: Each reciprocal portal is visited from both rooms. The
 // ceiling-step masonry already draws front and back faces, so allowing
 // both rooms to submit it creates coincident duplicate geometry and
 // depth fighting. Give the lower indexed room sole ownership.
 const bool ownsFlatPortalStep=i<static_cast<size_t>(resolvedWallNeighbor);
 if(matchedPhysicalPortal && portalApertureFitsCeiling &&
    ownsFlatPortalStep &&
    !eitherVault && !r.outdoor && !adjacent.outdoor &&
    sectorSolidWallsVisible && sectorArchitectureDiagnostic!=2 &&
    upperCeil>lowerCeil+.015){
  // v2.59.318: join the upper portal course to both ceiling surfaces.
  // A small overlap avoids a subpixel crack where the independently
  // rasterized ceiling and portal wall meet. Keep this course strictly
  // above the portal opening (no change to door/portal collision).
  constexpr double roofJointOverlap=.006;
  const double courseBottom=lowerCeil-roofJointOverlap;
  // The old top overlap protruded above the taller room ceiling and could
  // become visible through adjacent roof/portal openings. Retain the lower
  // seam overlap but terminate the course at the actual higher ceiling.
  const double courseTop=upperCeil;
  if(std::isfinite(courseBottom) && std::isfinite(courseTop) &&
     courseTop>courseBottom+.01){
   // v2.82: resolved reciprocal portal height-step caps need a visible face from BOTH rooms.
   // A single one-sided quad left the reverse-facing doorway transparent,
   // despite a valid reciprocal portal. Keep the back skin slightly offset
   // so the two depth surfaces do not z-fight.
   const sector::V edge=wall.b-wall.a;
   const double edgeLen=std::sqrt(sector::len2(edge));
   if(std::isfinite(edgeLen) && edgeLen>1e-6){
    // v2.358: Long cathedral transitions previously became one huge
    // 15+ metre quad. Divide into bounded masonry bays so a single
    // pathological primitive cannot span the entire portal frontage.
    // Preserve the complete height step and the reverse-facing skin.
    const int capBays=std::clamp(int(std::ceil(edgeLen/2.0)),1,32);
    // Flat-ceiling Gothic masonry still needs a Gothic finish. Previously
    // this independent cap used the raw procedural wall material, even
    // when both adjoining rooms were Gothic masonry halls.
    const int capMaterial=(isGothicMasonryKind(r.kind)||
                           isGothicMasonryKind(adjacent.kind))?6:wall.material;
    const sector::V offset={-edge.y*(.006/edgeLen),edge.x*(.006/edgeLen)};
    // v2.365: Keep one vertical wallQuad per horizontal bay. The v2.364
    // outer 2-metre course split reset wallQuad's height-relative
    // Gothic base/cornice relief on every course, creating repeated
    // horizontal bands. wallQuad already tessellates its lighting and
    // basalt relief internally; splitting the physical wall vertically
    // changes the material appearance without adding useful coverage.
    // Preserve bounded horizontal bays and two-sided coverage.
    const int capCourses=1;
    for(int bay=0;bay<capBays;++bay){
     const double t0=double(bay)/capBays,t1=double(bay+1)/capBays;
     const sector::V a=wall.a+edge*t0,b=wall.a+edge*t1;
     wallQuad(a,b,courseBottom,courseBottom,courseTop,courseTop,capMaterial,art);
     wallQuad(b+offset,a+offset,courseBottom,courseBottom,
              courseTop,courseTop,capMaterial,art);
    }
    // A frame-rate diagnostic produced thousands of repeated lines per
    // capture. Record each ownership edge once per generated world.
    if(const char* audit=std::getenv("RETRO_FPS_PORTAL_STEP_AUDIT");audit && *audit=='1'){
     static const sector::World* auditWorld=nullptr;
     static uint32_t auditSeed=0;
     static std::set<std::pair<size_t,size_t>> reported;
     if(auditWorld!=&w || auditSeed!=game.factorySeed){
      reported.clear();auditWorld=&w;auditSeed=game.factorySeed;
     }
     if(reported.insert({i,wallIndex}).second)
      std::fprintf(stderr,
       "FLAT_PORTAL_STEP_BUILT: room=%zu neighbor=%d bays=%d courses=%d width=%.3f "
       "bottom=%.3f top=%.3f material=%d\n",
       i,resolvedWallNeighbor,capBays,capCourses,edgeLen,courseBottom,courseTop,
       capMaterial);
    }
   }
  }
 }
}
// v2.83: render the same validated neighbor used by the wall ownership
// and upper-cap paths. Closed door walls can store neighbor=-1; treating
// them as solid here used to produce an opaque wall across a real doorway.
// Keep door meshes as the sole closure, and do not dereference stale indices.
// v2.342: A full-height portal's dark rectangle can be the view INTO
// its neighboring room, not missing masonry above it. Record the actual
// walkable aperture, ceiling step, and sampled vault springlines before
// any backing, portal header or architectural frame is submitted.
// This is observational: it cannot alter portal collision or appearance.
if(verbosePortalAudit() && hasValidPortalNeighbor && int(i)<resolvedWallNeighbor){
 const auto& portalOther=w.rooms[resolvedWallNeighbor];
 const sector::V portalMid=(wall.a+wall.b)*.5;
 const double portalFloor=std::max({r.floorAt(portalMid),
                                   portalOther.floorAt(portalMid),wall.sill});
 const double portalSharedCeiling=std::min(r.ceil,portalOther.ceil);
 // v2.385: Use the physical reciprocal portal envelope when available.
 // A single-side lintel sentinel is not proof of a full-height opening.
 // Report asymmetric lintels explicitly instead of labelling them as a
 // genuine full-height portal in the visual-envelope diagnostics.
 bool reciprocalFullHeight=false;
 bool reciprocalLintelFound=false;
 double reciprocalLintel=0.0;
 for(const auto& back:portalOther.walls){
  if(back.neighbor!=int(i))continue;
  const auto nearPoint=[](sector::V a,sector::V b){
   return sector::len2(a-b)<=.04*.04;
  };
  if((nearPoint(back.a,wall.a)&&nearPoint(back.b,wall.b))||
     (nearPoint(back.a,wall.b)&&nearPoint(back.b,wall.a))){
   reciprocalLintel=back.lintel;reciprocalLintelFound=true;break;
  }
 }
 reciprocalFullHeight=reciprocalLintelFound &&
  wall.lintel<=0.0 && reciprocalLintel<=0.0;
 const double portalTop=reciprocalFullHeight?portalSharedCeiling:
  std::min(portalSharedCeiling,
   wall.lintel>0.0?wall.lintel:
   (reciprocalLintelFound && reciprocalLintel>0.0?
     reciprocalLintel:portalSharedCeiling));
 if(reciprocalLintelFound && ((wall.lintel<=0.0)!=(reciprocalLintel<=0.0)))
  std::fprintf(stderr,
   "PORTAL_ENVELOPE_ASYMMETRY: room=%zu neighbor=%d wall=%zu "
   "lintel=%.3f reciprocal_lintel=%.3f\n",
   i,resolvedWallNeighbor,wallIndex,wall.lintel,reciprocalLintel);
 const bool vaultedHere=roomHasVaultCanopy(r)||roomUsesAdaptiveVault(r);
 const bool vaultedThere=roomHasVaultCanopy(portalOther)||roomUsesAdaptiveVault(portalOther);
 const double vaultHere=vaultedHere?vaultBoundaryElevation(r,portalMid):r.ceil;
 const double vaultThere=vaultedThere?vaultBoundaryElevation(portalOther,portalMid):portalOther.ceil;
 const double portalSpan=std::sqrt(sector::len2(wall.b-wall.a));
 const double apertureHeight=portalTop-portalFloor;
 const double upperStep=std::max(r.ceil,portalOther.ceil)-portalSharedCeiling;
 std::fprintf(stderr,
  "PORTAL_VISIBLE_ENVELOPE: room=%zu neighbor=%d wall=%zu "
  "span=%.3f floor=%.3f aperture_top=%.3f aperture_height=%.3f "
  "room_ceil=%.3f neighbor_ceil=%.3f ceiling_step=%.3f "
  "room_vault=%d neighbor_vault=%d room_spring=%.3f neighbor_spring=%.3f "
  "full_height=%d door_owned=%d\n",
  i,resolvedWallNeighbor,wallIndex,portalSpan,portalFloor,portalTop,
  apertureHeight,r.ceil,portalOther.ceil,upperStep,
  vaultedHere?1:0,vaultedThere?1:0,vaultHere,vaultThere,
  reciprocalFullHeight?1:0,isDoorWall(i,wallIndex,game.doors)?1:0);
}
// v2.355: Consistent stone ownership across portal backing, lower infill,
// and structural jambs. The prior render path used raw procedural materials
// and hardcoded bright material 1 for the jambs even at Gothic vaults.
const bool gothicPortalMaterial=!r.outdoor &&
 (roomHasVaultCanopy(r)||roomUsesAdaptiveVault(r)||
  (hasValidPortalNeighbor &&
   (roomHasVaultCanopy(w.rooms[resolvedWallNeighbor])||
    roomUsesAdaptiveVault(w.rooms[resolvedWallNeighbor]))));
const int portalStructuralMaterial=gothicPortalMaterial?6:wall.material;
const int portalJambMaterial=gothicPortalMaterial?6:1;
const int geometryNeighbor=hasValidPortalNeighbor ? resolvedWallNeighbor : -1;
auto a=wall.a,b=wall.b;double fa=r.floorAt(a),fb=r.floorAt(b);if(geometryNeighbor<0){
  // Cathedral landmark solid walls use basalt; doors remain independently owned.
  const bool landmark=!r.outdoor&&(r.kind==72||r.kind==73)&&r.ceil-r.floor>=6.5;
  // Keep metal as a narrow accent, not every third cathedral wall.
  // Large oxidized-metal wall sheets previously read as flat brown panels.
  const int finish=landmark?6:wall.material;
  if(sectorSolidWallsVisible && sectorArchitectureDiagnostic!=2 && !isDoorWall(i,wallIndex,game.doors))wallQuad(a,b,fa,fb,r.ceil,r.ceil,finish,art);continue;}auto& n=w.rooms[geometryNeighbor];double lowerA=std::max({fa,n.floorAt(a),wall.sill}),lowerB=std::max({fb,n.floorAt(b),wall.sill});double upper=std::min({r.ceil,n.ceil,wall.lintel>0?wall.lintel:1e6});if(lowerA>=upper||lowerB>=upper){
  // v2.59.97: a collapsed portal must not silently become a full-height
  // opaque slab when a generated moving door owns this wall. The door mesh
  // remains the sole visible closure; other impassable portals stay sealed.
  if(sectorSolidWallsVisible && !isDoorWall(i,wallIndex,game.doors) && sectorArchitectureDiagnostic!=2)
   wallQuad(a,b,fa,fb,r.ceil,r.ceil,portalStructuralMaterial,art);
  continue;
 }if(sectorSolidWallsVisible && sectorArchitectureDiagnostic!=2 &&
      !isDoorWall(i,wallIndex,game.doors) &&
      (lowerA>fa+1e-5||lowerB>fb+1e-5)){
  // Lower portal infill is solid backing, not a portal header. Respect F13
  // and the wall-only isolation mode so removal measurements attribute its
  // pixels to the correct pass. Never paint it over a door-owned opening.
  const double capA=std::min(lowerA,r.ceil),capB=std::min(lowerB,r.ceil);
  if(capA>fa+1e-5 || capB>fb+1e-5)
   wallQuad(a,b,fa,fb,capA,capB,portalStructuralMaterial,art);
 }// v2.56.7: Portal headers must terminate at the visible vault boundary,
 // rather than spanning into the curved ceiling volume as a flat slab.
 // Sample both endpoints; a curved vault edge is tessellated below.
 if(sectorPortalHeadersVisible && int(i)<geometryNeighbor && upper<std::min(r.ceil,n.ceil)-1e-5){
  const bool vaulted=roomHasVaultCanopy(r)||roomUsesAdaptiveVault(r)||roomHasVaultCanopy(n)||roomUsesAdaptiveVault(n);
  const double sharedCeiling=std::min(r.ceil,n.ceil);
  const int slices=vaulted?64:1; // v2.62: match sampled vault seam density
  for(int slice=0;slice<slices;++slice){
   const double t0=double(slice)/slices,t1=double(slice+1)/slices;
   const sector::V p0=a+(b-a)*t0,p1=a+(b-a)*t1;
   const double top0=vaulted?std::clamp(std::min(vaultBoundaryElevation(r,p0),vaultBoundaryElevation(n,p0)),upper,sharedCeiling):sharedCeiling;
   const double top1=vaulted?std::clamp(std::min(vaultBoundaryElevation(r,p1),vaultBoundaryElevation(n,p1)),upper,sharedCeiling):sharedCeiling;
   if(std::max(top0,top1)>upper+.01)
    wallQuad(p0,p1,upper,upper,top0,top1,vaulted?6:wall.material,art);
  }
 }
 // Architectural portal frame: two thin edge piers and a lintel, never a panel across the opening.
 if(int(i)<geometryNeighbor && !isDoorWall(i,wallIndex,game.doors) && upper>std::max(lowerA,lowerB)+.15){
  const sector::V edge=b-a;const double span=std::sqrt(sector::len2(edge));
  if(span>.8){
   const double thickness=std::min(.12,span*.035);
   const sector::V offset=edge*(thickness/span);
   glColor3f(.45f,.43f,.39f);
   // Interpolate jamb foot heights along the actual sloping portal sill.
   // A flat foot on a sloped opening can push a jamb below the adjacent
   // floor, leaving an oversized wedge at cathedral transitions.
   const double edgeFraction=thickness/span;
   const double innerA=lowerA+(lowerB-lowerA)*edgeFraction;
   const double innerB=lowerB+(lowerA-lowerB)*edgeFraction;
   wallQuad(a,a+offset,lowerA,innerA,upper,upper,portalJambMaterial,art);
   wallQuad(b-offset,b,innerB,lowerB,upper,upper,portalJambMaterial,art);
   // v2.159: Avoid an extra full-width header at a vaulted or
   // full-height opening. The roof/header pass owns that transition.
   // Small trim is only safe above a real lintel and below both roofs.
   if(wall.lintel>0 && upper+.12<std::min(r.ceil,n.ceil) &&
      !roomHasVaultCanopy(r) && !roomUsesAdaptiveVault(r) &&
      !roomHasVaultCanopy(n) && !roomUsesAdaptiveVault(n))
     wallQuad(a,b,upper,upper,upper+.12,upper+.12,portalJambMaterial,art);
  }
 }
 // Portal jambs: actual opening remains governed by the sector portal geometry.
 if(int(i)<geometryNeighbor && !isDoorWall(i,wallIndex,game.doors) && upper>std::max(lowerA,lowerB)+.15){
 glDisable(GL_TEXTURE_2D);glColor3f(.17f,.14f,.12f);glLineWidth(3);auditedBegin(GL_LINES);v(a,std::min(lowerA,upper));v(a,upper);v(b,std::min(lowerB,upper));v(b,upper);auditedEnd();glEnable(GL_TEXTURE_2D);
 }}}
// v2.59.178: Draw existing architectural geometry after opaque wall backing.
// Keep the real depth buffer (doors and portals remain solid and unchanged).
// A bounded polygon offset only resolves coplanar trim against its own backing;
// hidden architecture remains hidden rather than being drawn through walls.
// v2.64: automated pass-isolation diagnostic. The normal renderer is unchanged.
// Only the single optional diagnostic capture suppresses decoration draw calls.
const bool isolateCathedralArchitecture=[](){
 const char* flag=std::getenv("RETRO_FPS_ISOLATE_ARCHITECTURE");
 return flag && std::strcmp(flag,"1")==0;
}();
if(sectorOrnamentVisible && !isolateCathedralArchitecture && isolatePass!="decoration"){
 const char* ornamentRoomFilter=std::getenv("RETRO_FPS_ORNAMENT_ROOM");
 const std::string ornamentRoomSelection=ornamentRoomFilter?ornamentRoomFilter:"";
 const char* farCull=std::getenv("RETRO_FPS_ARCH_FAR_CULL");
 const bool farCullEnabled=farCull && std::strcmp(farCull,"1")==0;
 const double radialLimit=farCullEnabled?farPlane*std::sqrt(1.+(top/nearPlane)*(top/nearPlane)*(1.+aspect*aspect)):0.;
 for(size_t roomIndex=0;roomIndex<w.rooms.size();++roomIndex){
  if(ornamentRoomFilter && ornamentRoomSelection!=std::to_string(roomIndex))continue;
  const auto& ornamentRoom=w.rooms[roomIndex];
  const double distance2=sector::len2(ornamentRoom.center-p);
  // Horizontal bounds only: skip rooms wholly beyond the projection far distance.
  // Extra margin covers ordinary architectural protrusions; opt-in experiment.
  if(farCullEnabled && !ornamentRoomFilter && distance2>radialLimit*radialLimit){
   double radius2=0.;
   for(const auto& wall:ornamentRoom.walls){
    radius2=std::max({radius2,sector::len2(wall.a-ornamentRoom.center),sector::len2(wall.b-ornamentRoom.center)});
   }
   // A far plane is view-depth, not radial distance: do not use 120 as a radial cutoff.
   if(std::sqrt(distance2)>radialLimit+std::sqrt(radius2)+20.)continue;
  }
  // Apply the existing distance policy before per-room lighting and GL state queries.
  // Canopies and adaptive vaults own the roof even at the far end of a sight line.
  if(ornamentRoom.walls.size()<3 || (distance2>70.*70. &&
     !roomHasVaultCanopy(ornamentRoom) && !roomUsesAdaptiveVault(ornamentRoom)))continue;
  ArchitectureTraceScope roomTrace(static_cast<int>(roomIndex));
  // Diagnostic-only ornament ownership isolation: keep ordinary gameplay unchanged.
  // Use alongside ceiling/vault room filters to distinguish roof from decoration.
  setRoomLights(ornamentRoom,game.factorySeed);if(isolatePass=="lighting")roomLights.clear();
  PrimitivePassScope pass("architectural_decoration");
  const bool fogOn=glIsEnabled(GL_FOG)==GL_TRUE,alphaOn=glIsEnabled(GL_ALPHA_TEST)==GL_TRUE;
  const bool depthOn=glIsEnabled(GL_DEPTH_TEST)==GL_TRUE;
  if(sectorArchitectureDiagnostic==1){glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);}
  else {glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);}
  glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(-1.f,-1.f);
  beginRoofProbe();probeRoofColor=true;
  architecture(w,ornamentRoom,roomIndex,art,distance2,game.factorySeed,game.doors);
  probeRoofColor=false;endRoofProbe(fogOn,alphaOn);
  glDisable(GL_POLYGON_OFFSET_FILL);
  if(sectorArchitectureDiagnostic==1){glDepthMask(GL_TRUE);if(depthOn)glEnable(GL_DEPTH_TEST);}
 }
}
if(activeGeometryProbe())std::fprintf(stderr,"GEOMETRY_PROBE_DRAW: mode=%s wall_vertices=%llu roof_colors=%llu\n",activeGeometryProbe()==1?"walls":"ceilings",probeWallVertices,probeRoofColors);
// Opaque alpha-tested billboards use the same depth buffer as world geometry.
glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);
// Camera-facing sprite artwork with deterministic walk/attack animation.
for(const auto& actor:game.actors){PrimitivePassScope actorPass("actor_sprite");if(!actor.active||sector::len2(actor.position-p)>110.0*110.0)continue;
 int id=sector::locate(w,actor.position);double base=id>=0?w.rooms[id].floorAt(actor.position):0;
 if(actor.type==sector::ActorType::Enemy){double bob=.05*std::sin(animation*6+actor.position.x);glColor3f(1,.75f+.25f*float(std::sin(animation*4+actor.position.y)*.5+.5),actor.hitReaction>0?.25f:1.f);billboard(actor.position,base+bob+std::sin(actor.animation)*.035,actor.kind==sector::EnemyKind::Heavy?1.85:1.55,actor.kind==sector::EnemyKind::Heavy?1.15:.95,angle,actor.kind==sector::EnemyKind::Heavy?art.heavy:actor.kind==sector::EnemyKind::Runner?art.runner:(actor.aiState==sector::AIState::Retreat?art.enemyBack:(actor.aiState==sector::AIState::Attack?art.enemyAttack:(actor.aiState==sector::AIState::Patrol?((int)(animation*5+actor.position.x)&1?art.enemyWalk:art.enemySide):art.enemy))));}
 else {if(actor.type==sector::ActorType::Key)glColor3f(1,.85f,.18f);else if(actor.type==sector::ActorType::Switch)glColor3f(.2f,1.f,.7f);else if(actor.type==sector::ActorType::Cache)glColor3f(1.f,.45f,.2f);else if(actor.type==sector::ActorType::Barrel)glColor3f(.95f,.2f,.12f);else glColor3f(1,1,1);if(actor.type==sector::ActorType::Barrel){
   glColor3f(1,1,1);billboard(actor.position,base+.05,1.05,.85,angle,art.barrel);
 }else {GLuint sprite=actor.type==sector::ActorType::Health?art.health:actor.type==sector::ActorType::Key?art.key:actor.type==sector::ActorType::Switch?art.switchPanel:actor.type==sector::ActorType::Cache?art.cache:art.ammo;
   glColor3f(1,1,1);billboard(actor.position,base+.14+.06*std::sin(animation*3),actor.type==sector::ActorType::Switch?.95:.55,actor.type==sector::ActorType::Switch?.8:.55,angle,sprite);}
 }}
// v2.59.243: native, seed-stable architectural decoration placement.
// The generator's tile-grid architecture_plan.json is a separate coordinate
// system and must NOT be interpreted as sector-world coordinates.
// Decorate only sufficiently spacious rooms; keep ornaments away from
// door portals, walls and one another. These are visual-only billboards.
 // Emit a single per-process placement summary rather than spamming each frame.
 struct DecorationPlacementStats { unsigned eligible=0, accepted=0, wall=0, doorway=0, neighbor=0, distant=0; };
 DecorationPlacementStats placementStats;
 struct AssemblyPlacementStats { unsigned candidates=0, accepted=0, wallRejected=0, doorwayRejected=0, neighborRejected=0, noAnchor=0, centerRejected=0, roofRejected=0, meshBlocks=0, supportBlocks=0, crownBlocks=0; };
 AssemblyPlacementStats assemblyStats;
 // A/B visual proof: identical seed and camera, with polygonal assemblies
 // hidden only at draw time. Placement decisions remain unchanged.
 const bool hideAssemblyMeshes=[](){const char* v=std::getenv("RETRO_FPS_HIDE_ASSEMBLIES");return v&&std::string(v)=="1";}();
 unsigned drawnAssemblies=0;
 struct PlacedDecorationBounds { sector::V center; double radius, bottom, top; unsigned family; unsigned attachment=0; };
 std::vector<PlacedDecorationBounds> placedArchitecturalDetails;
 // Height-aware clearance permits genuinely separated vertical decoration layers.
 // Family is recorded for future explicit structural attachment metadata; no
 // arbitrary family exemptions are made without a validated connection.

 // Visual billboards only: this is a conservative native footprint check, not a
 // mesh intersection proof. Structural geometry remains untouched.
 for(size_t ri=0;ri<w.rooms.size();++ri){
   PrimitivePassScope decorationPass("architectural_decoration");
   const auto& room=w.rooms[ri];
   // v2.59.269: widen the placement search to alternating rooms. The
   // original every-fourth-room selection left most captured sightlines
   // without any assembly. Existing room selections are unchanged.
   // v2.59.277: evaluate every room. Previously odd-indexed rooms were
   // never considered, leaving entire camera viewpoints without any
   // polygonal Gothic architecture. All safety/clearance gates remain.
   if(room.walls.size()<4)continue;
   sector::V c{0,0};for(const auto& wall:room.walls)c=c+wall.a;
   c=c*(1.0/room.walls.size());
   if(sector::len2(c-p)>95.0*95.0){++placementStats.distant;continue;}
   ++placementStats.eligible;
   // Room center must be well separated from every boundary segment.
   // Using the projection to the finite segment avoids infinite-line false positives.
   bool safe=true;
   constexpr double wallClearance=1.25;
   for(const auto& wall:room.walls){
     const double dx=wall.b.x-wall.a.x,dy=wall.b.y-wall.a.y;
     const double denom=dx*dx+dy*dy;
     if(denom<1e-10){safe=false;break;}
     const double t=std::clamp(((c.x-wall.a.x)*dx+(c.y-wall.a.y)*dy)/denom,0.0,1.0);
     const double ex=c.x-(wall.a.x+t*dx),ey=c.y-(wall.a.y+t*dy);
     if(ex*ex+ey*ey<wallClearance*wallClearance){safe=false;break;}
   }
   if(!safe){++placementStats.wall;continue;}
   // No freestanding ornament may occupy a door's passage envelope.
   for(const auto& door:game.doors){
     if(door.room!=static_cast<int>(ri) && door.otherRoom!=static_cast<int>(ri))continue;
     const auto& dr=w.rooms[door.room];
     if(door.wall<0 || static_cast<size_t>(door.wall)>=dr.walls.size())continue;
     const auto& edge=dr.walls[door.wall];
     const double mx=(edge.a.x+edge.b.x)*.5,my=(edge.a.y+edge.b.y)*.5;
     const double dx=c.x-mx,dy=c.y-my;
     if(dx*dx+dy*dy<2.25*2.25){safe=false;break;}
   }
   if(!safe){++placementStats.doorway;continue;}
   // Native world-space footprint validation. Test the actual billboard width
   // rather than only center distance, preserving clearance for wide ornaments.
   unsigned variation=unsigned(game.factorySeed)^unsigned(ri*0x9e3779b9u);
   const double footprintRadius=(variation%5==0)?.45:.55;
   constexpr double neighborMargin=.20;
   // Additional candidate rooms explicitly try a polygonal Gothic
   // assembly. The complete existing wall/portal/neighbor clearance
   // checks still decide whether it can be submitted safely.
   // Preserve all previously eligible even-room choices. Odd rooms now
   // receive a genuine Gothic candidate, rather than being omitted.
   const unsigned family=(ri%2!=0 || ri%4==2)?2u:variation%5;
   const double tall=(family==0)?2.4:(family==2)?2.1:1.4;
   const double bottom=room.floorAt(c)+.04;
   const double top=bottom+tall;
   for(const auto& previous:placedArchitecturalDetails){
     // Separate vertical envelopes never intersect, even if their XY footprints do.
     const architecture::Envelope candidate{c.x,c.y,footprintRadius,bottom,top,0};
     const architecture::Envelope existing{previous.center.x,previous.center.y,previous.radius,previous.bottom,previous.top,previous.attachment};
     if(architecture::invalidOverlap(candidate,existing,neighborMargin)){safe=false;break;}
   }
   if(!safe){++placementStats.neighbor;continue;}
   GLuint detail=(family==0)?art.spire:(family==1)?art.crystal:(family==2)?art.arch:(family==3)?art.ornament:art.prop;
   glColor3f(.78f,.88f,.95f);
   if(family!=2){
     billboard(c,bottom,tall,(family==0)?.9:1.1,angle,detail);
     placedArchitecturalDetails.push_back({c,footprintRadius,bottom,top,family,0});
     ++placementStats.accepted;
   } // Family 2 reserves its center for a connected polygonal assembly, not a colliding billboard.
   // v2.59.250: Render real depth-tested polygonal masonry, not billboards.
   // These pieces remain decorative (no collision topology changes).
   ArchitecturalCounterScope assemblyCounterScope;
   auto masonryBlock=[](double x,double y,double z0,double z1,double hx,double hy){


     const double x0=x-hx,x1=x+hx,y0=-y-hy,y1=-y+hy;
       if(referenceDraw){countedBegin(GL_QUADS);}
     glColor3f(.33f,.39f,.49f);
     countedVertex3d(x0,z0,y0);countedVertex3d(x1,z0,y0);countedVertex3d(x1,z1,y0);countedVertex3d(x0,z1,y0);
     glColor3f(.25f,.31f,.41f);
     countedVertex3d(x1,z0,y1);countedVertex3d(x0,z0,y1);countedVertex3d(x0,z1,y1);countedVertex3d(x1,z1,y1);
     glColor3f(.41f,.46f,.54f);
     countedVertex3d(x0,z0,y1);countedVertex3d(x0,z0,y0);countedVertex3d(x0,z1,y0);countedVertex3d(x0,z1,y1);
     glColor3f(.29f,.35f,.45f);
     countedVertex3d(x1,z0,y0);countedVertex3d(x1,z0,y1);countedVertex3d(x1,z1,y1);countedVertex3d(x1,z1,y0);
     glColor3f(.45f,.49f,.56f);
     countedVertex3d(x0,z1,y0);countedVertex3d(x1,z1,y0);countedVertex3d(x1,z1,y1);countedVertex3d(x0,z1,y1);
       if(referenceDraw){countedEnd();}

   };
   // v2.59.249: a deterministic, connected visual assembly prototype.
   // Two polygonal supports flank a tapered seven-stone arch crown. These are
   // depth-tested decorative meshes, not collision-bearing structural walls.
   // Reserve all three envelopes atomically; reject the entire assembly if
   // a doorway, wall or unrelated decoration would be obstructed.
   // v2.149: cathedral rooms were excluded from *all* polygonal assemblies.
   // This made the showcase test unable to display the new bays regardless of
   // how well the placement geometry passed. Permit cathedral candidates;
   // the existing portal, wall, ceiling, neighbor and room-ownership gates
   // still reject unsafe placements. Keep cathedral piers shorter to avoid
   // obscuring existing vault joints.
   if(family==2 && room.walls.size()>=4){
     ++assemblyStats.candidates;
     const unsigned attachment=static_cast<unsigned>(ri)+1u;
     const double span=.78, supportRadius=.20, archRadius=1.07; // Seven crown voussoirs span both support centers; include outer mesh edges.
     // v2.59.278: wall-attached nave bay, not a freestanding arch in
     // the player's central sightline. Use the longest boundary as an anchor
     // and place the complete assembly toward the room interior. Both A/B
     // variants use exactly the same anchor and reservation geometry.
     sector::V axis{1.0,0.0};
     sector::V wallMid=c;
     // v2.59.279: prioritize long, door-free wall bays. The previous
     // longest-wall-only rule could place a nave arch directly in front of
     // the principal portal, even when a suitable blank wall existed.
     // Selection is deterministic and independent of the A/B visibility flag.
     double longestWall2=0.0;
     for(size_t wallIndex=0;wallIndex<room.walls.size();++wallIndex){
       const auto& wall=room.walls[wallIndex];
       const sector::V edge=wall.b-wall.a;
       const double edge2=sector::len2(edge);
       // A full 2.04-unit support span needs a substantial uninterrupted bay.
       if(edge2<3.50*3.50)continue;
       bool portalWall=false;
       for(const auto& door:game.doors){
         if(door.room==static_cast<int>(ri) && door.wall==static_cast<int>(wallIndex)){
           portalWall=true;break;
         }
         // A reciprocal doorway may be owned by the adjacent room. Its
         // midpoint still lies on our matching boundary in world space.
         if(door.otherRoom==static_cast<int>(ri) && door.room>=0 &&
            static_cast<size_t>(door.room)<w.rooms.size()){
           const auto& other=w.rooms[door.room];
           if(door.wall>=0 && static_cast<size_t>(door.wall)<other.walls.size()){
             const auto& portal=other.walls[door.wall];
             const sector::V mid=(portal.a+portal.b)*.5;
             const sector::V v=wall.b-wall.a;
             const double t=std::clamp(sector::dot(mid-wall.a,v)/edge2,0.0,1.0);
             if(sector::len2(mid-(wall.a+v*t))<.30*.30){portalWall=true;break;}
           }
         }
       }
       if(portalWall)continue;
       if(edge2>longestWall2){
         longestWall2=edge2;
         axis=edge*(1.0/std::sqrt(edge2));
         wallMid=(wall.a+wall.b)*.5;
       }
     }
     if(axis.x<0.0 || (std::abs(axis.x)<1e-8 && axis.y<0.0))axis=axis*(-1.0);
     // v2.148: use the boundary normal, not a vector to the room centroid.
     // A centroid offset can be oblique on irregular polygons and moves the
     // assembly sideways into the very wall whose clearance it must satisfy.
     // Test a short step on either side of the chosen boundary to determine
     // the actual room interior; if neither side belongs to this room, reject.
     const sector::V normal{-axis.y,axis.x};
     const sector::V probeA=wallMid+normal*.10;
     const sector::V probeB=wallMid-normal*.10;
     const bool sideA=sector::locate(w,probeA)==static_cast<int>(ri);
     const bool sideB=sector::locate(w,probeB)==static_cast<int>(ri);
     const bool validAnchorSide=(sideA!=sideB);
     const sector::V inward=(sideA?normal:normal*(-1.0));
     // For very narrow/degenerate rooms, clearance below rejects the bay.
     // v2.147: the previous 1.30-unit inset was mathematically incompatible
     // with the crown envelope: radius 1.07 + wall clearance .45 = 1.52.
     // Consequently every otherwise suitable bay failed the wall test.
     // Inset the whole assembly by 1.80 units and keep the normal polygon,
     // center, doorway and neighbor safety gates below.
     constexpr double assemblyWallInset=1.80;
     const sector::V assemblyCenter=validAnchorSide
         ? wallMid+inward*assemblyWallInset : c;
     const double assemblyBottom=room.floorAt(assemblyCenter)+.04;
     const double assemblyAngleDegrees=-std::atan2(axis.y,axis.x)*(180.0/3.14159265358979323846);
     // Scale the bay to available headroom instead of leaving short, toy-sized
     // gateways below tall cathedral ceilings. Keep a conservative crown gap.
     const double availableHeight=room.ceil-assemblyBottom-.25;
     // v2.59.326: limit free-standing decorative gateway height in cathedral rooms.
     // The old 3.65m piers obscured the actual vault/wall joint in close views.
     const bool cathedralBay=(room.kind==72 || room.kind==73);
     const double supportHeight=std::clamp(availableHeight-.82,1.78,cathedralBay?2.15:3.65);
     const double supportTop=assemblyBottom+supportHeight;
     const double archBottom=supportTop-.14, archTop=archBottom+.68; // Seven-step crown rises to +.58; base overlaps piers intentionally.
     const sector::V left=assemblyCenter-axis*span, right=assemblyCenter+axis*span;
     const architecture::Envelope pieces[3]={
       {left.x,left.y,supportRadius,assemblyBottom,supportTop,attachment},
       {right.x,right.y,supportRadius,assemblyBottom,supportTop,attachment},
       {assemblyCenter.x,assemblyCenter.y,archRadius,archBottom,archTop,attachment}};
     // Prevent enlarged meshes from piercing the actual room ceiling.
     // The floor/ceiling envelope is validated before any GPU submission.
     const bool ceilingSafe=std::isfinite(archTop) && std::isfinite(room.ceil) &&
         archTop<=room.ceil-.18 && availableHeight>=2.20 &&
         supportTop>assemblyBottom && archBottom>assemblyBottom;
     bool assemblySafe=longestWall2>0.0 && validAnchorSide && ceilingSafe &&
         sector::locate(w,assemblyCenter)==static_cast<int>(ri);
     // Preserve a deterministic clear center of the room. Do not depend on
     // camera position: moving the player must never pop geometry in/out.
     // A center corridor needs player clearance; the old 2.57-unit
     // exclusion combined with the wall inset rejected most ordinary rooms.
     // A 1.10-unit corridor is retained; actual door envelopes are checked
     // independently for every assembly piece below.
     constexpr double centerCorridorRadius=1.10;
     if(sector::len2(assemblyCenter-c)<centerCorridorRadius*centerCorridorRadius){
       assemblySafe=false;++assemblyStats.centerRejected;
     }
     if(longestWall2<=0.0 || !validAnchorSide)++assemblyStats.noAnchor;
     if(!ceilingSafe)++assemblyStats.roofRejected;
     if(longestWall2>0.0 && validAnchorSide && sector::locate(w,assemblyCenter)!=static_cast<int>(ri))++assemblyStats.wallRejected;
     for(const auto& piece:pieces){
       if(!assemblySafe)break;
       for(const auto& wall:room.walls){
         const double dx=wall.b.x-wall.a.x,dy=wall.b.y-wall.a.y;
         const double denom=dx*dx+dy*dy;
         if(denom<1e-10){assemblySafe=false;++assemblyStats.wallRejected;break;}
         const double t=std::clamp(((piece.x-wall.a.x)*dx+(piece.y-wall.a.y)*dy)/denom,0.0,1.0);
         const double ex=piece.x-wall.a.x-t*dx,ey=piece.y-wall.a.y-t*dy;
         if(ex*ex+ey*ey<(piece.radius+.45)*(piece.radius+.45)){assemblySafe=false;++assemblyStats.wallRejected;break;}
       }
       if(!assemblySafe)break;
       for(const auto& door:game.doors){
         if(door.room!=static_cast<int>(ri) && door.otherRoom!=static_cast<int>(ri))continue;
         const auto& dr=w.rooms[door.room];
         if(door.wall<0 || static_cast<size_t>(door.wall)>=dr.walls.size())continue;
         const auto& edge=dr.walls[door.wall];
         const double dx=piece.x-(edge.a.x+edge.b.x)*.5,dy=piece.y-(edge.a.y+edge.b.y)*.5;
         if(dx*dx+dy*dy<(2.25+piece.radius)*(2.25+piece.radius)){assemblySafe=false;++assemblyStats.doorwayRejected;break;}
       }
       if(!assemblySafe)break;
       for(const auto& previous:placedArchitecturalDetails){
         const architecture::Envelope existing{previous.center.x,previous.center.y,previous.radius,previous.bottom,previous.top,previous.attachment};
         if(architecture::invalidOverlap(piece,existing,.20)){assemblySafe=false;++assemblyStats.neighborRejected;break;}
       }
       if(!assemblySafe)break;
     }
     // A shared attachment ID permits deliberate seams only; support posts must remain separate.
     if(assemblySafe && architecture::invalidOverlap(pieces[0],pieces[1],.0)){
       assemblySafe=false;++assemblyStats.neighborRejected;
     }
     if(assemblySafe){
       ++assemblyStats.accepted;
       if(!hideAssemblyMeshes){
       ++drawnAssemblies;
       // The entire connected assembly uses one room-local transform. Both
       // piers and voussoirs rotate together, with no change to camera or
       // procedural placement in the hidden A/B variant.
       glPushMatrix();
       glTranslated(assemblyCenter.x,0.0,-assemblyCenter.y);
       glRotated(assemblyAngleDegrees,0.0,1.0,0.0);
       // Existing center ornament remains independent: only place the
       // support pair when its actual envelope is not intersected.
       const GLboolean crownTextured=glIsEnabled(GL_TEXTURE_2D);
       glDisable(GL_TEXTURE_2D);
       if(!referenceDraw)countedBegin(GL_QUADS);
       for(int k=0;k<2;++k){
         const auto& piece=pieces[k];
         // Three-dimensional pier: recessed shaft, wider foot and capital.
         // All meshes remain inside the prevalidated support envelope.
         const double localX=(k==0)?-span:span;
         masonryBlock(localX,0.0,piece.bottom,piece.bottom+.24,.24,.24);
         const double shaftWidth=.14+.012*static_cast<double>((ri+k)%3);
         // Articulated stone courses with real recessed mortar seams. Keep
         // every course inside the already validated pier envelope.
         constexpr int shaftCourses=5;
         const double shaftLow=piece.bottom+.24;
         const double shaftHigh=piece.top-.24;
         for(int course=0;course<shaftCourses;++course){
           const double courseLow=shaftLow+(shaftHigh-shaftLow)*course/shaftCourses;
           const double courseHigh=shaftLow+(shaftHigh-shaftLow)*(course+1)/shaftCourses;
           const double joint=.018;
           const double courseWidth=shaftWidth*(course%2==0?1.0:.95);
           masonryBlock(localX,0.0,courseLow+joint,courseHigh-joint,courseWidth,courseWidth);
         }
         masonryBlock(localX,0.0,piece.top-.24,piece.top,.24,.24);
         // A narrow engaged half-column adds a readable vertical silhouette
         // without widening the validated support footprint or blocking the bay.
         masonryBlock(localX, -.145, shaftLow,shaftHigh,.075,.065);
         masonryBlock(localX, .145, shaftLow,shaftHigh,.075,.065);
         // Three staggered capital courses create a stepped Gothic springing.
         masonryBlock(localX,0.0,piece.top-.22,piece.top-.17,.225,.22);
         masonryBlock(localX,0.0,piece.top-.13,piece.top-.09,.235,.23);
         assemblyStats.meshBlocks+=6+shaftCourses;assemblyStats.supportBlocks+=6+shaftCourses;
       }
       // v2.59.281: real wall-to-bay connections, not another isolated
       // freestanding gateway. The anchor is the selected door-free wall.
       // Longitudinal springing ribs meet wall-engaged pilasters, while a
       // high transverse tie visually links both piers. All these pieces
       // are above normal head height and never extend through a portal.
       // The A/B hidden mode suppresses these meshes with the assembly.
       const sector::V wallDelta=wallMid-assemblyCenter;
       const sector::V inwardNormal{-axis.y,axis.x};
       const double signedWallDepth=sector::dot(wallDelta,inwardNormal);
       const double wallDepth=std::abs(signedWallDepth);
       // The room-side end of the connector stays clear of the wall face.
       // Wall-attached pilasters intentionally meet the existing boundary.
       if(wallDepth>1.40 && wallDepth<3.10){
         const double wallSide=signedWallDepth>0.0?1.0:-1.0;
         const double engagedDepth=wallSide*(wallDepth-.24);
         const double linkMiddle=engagedDepth*.5;
         const double linkHalfDepth=std::abs(engagedDepth)*.5+.12;
         const double ribBase=std::max(supportTop-.18,room.ceil-.57);
         const double ribTop=std::min(room.ceil-.20,ribBase+.16);
         if(ribTop>ribBase+.06){
           for(int side=-1;side<=1;side+=2){
             const double x=side*span;
             // Attached shaft runs into the actual wall rather than
             // floating several metres away from it.
             masonryBlock(x,engagedDepth,assemblyBottom+.08,ribBase,.17,.18);
             masonryBlock(x,linkMiddle,ribBase,ribTop,.13,linkHalfDepth);
             // Corbel at the transition between pier and flying rib.
             masonryBlock(x,0.0,ribBase-.12,ribTop,.20,.27);
             assemblyStats.meshBlocks+=3;
             assemblyStats.supportBlocks+=1;
             assemblyStats.crownBlocks+=2;
           }
           // A narrow transverse tie near the vault joins both sides;
           // unlike a filled wall, it preserves the entire opening.
           masonryBlock(0.0,engagedDepth,ribBase,ribTop,span+.17,.12);
           ++assemblyStats.meshBlocks;++assemblyStats.crownBlocks;
         }
       }
       // v2.59.282: coordinated high-level vault lattice for each accepted bay.
       // This is a deliberately open rib network, never a ceiling-filling slab.
       // It is anchored to the same door-free wall bay as the piers, and its
       // lowest face remains above the validated arch crown.  The lattice is
       // limited to the interior half of the wall-to-bay span so it cannot
       // intrude into an unvalidated opposite room or a portal.
       const double vaultLow=archTop+.045;
       const double vaultHigh=std::min(room.ceil-.095,vaultLow+.105);
       const double vaultReach=std::min(1.12,std::max(.0,wallDepth-.48));
       if(vaultHigh>vaultLow+.035 && vaultReach>.30 &&
          wallDepth>1.40 && wallDepth<3.10){
         const double side=signedWallDepth>0.0?1.0:-1.0;
         // Two parallel longitudinal ribs, a center spine, and three
         // transverse cross-ties form readable Gothic ceiling bays.
         for(int rib=-1;rib<=1;++rib){
           const double x=rib*span*.80;
           masonryBlock(x,side*vaultReach*.48,vaultLow,vaultHigh,
                        rib==0?.075:.095,vaultReach*.48);
           ++assemblyStats.meshBlocks;++assemblyStats.crownBlocks;
         }
         // v2.182: all transverse ribs must stay inside the same validated
         // depth envelope as the longitudinal ribs. A fixed 0.18m offset
         // could overrun the usable lattice depth in short bays.
         const double inset=std::min(.18,vaultReach*.20);
         const double farTie=vaultReach-inset;
         for(int cross=0;cross<3;++cross){
           const double depth=side*(inset+(farTie-inset)*double(cross)/2.0);
           // The cross-tie must physically reach both outer longitudinal
           // ribs (at +/- span*.80). A half-width of span*.84 gives a
           // small structural overlap instead of a floating middle bar.
           const double crossHalfSpan=span*.92;
           masonryBlock(0.0,depth,vaultLow,vaultHigh,crossHalfSpan,.075);
           ++assemblyStats.meshBlocks;++assemblyStats.crownBlocks;
         }
         // v2.181: connect the upper arch to the overhead lattice with
         // short, solid stone springing posts. Previously the lattice began
         // above the arch crown with no physical bridge. The supports stay
         // entirely within the already validated assembly envelope, well
         // above the opening, and share its transform and A/B visibility.
         const double springLow=archTop-.055;
         const double springHigh=vaultHigh;
         if(springHigh>springLow+.045){
           for(int rib=-1;rib<=1;++rib){
             const double x=rib*span*.80;
             const double width=rib==0?.09:.11;
             // Join the near end of the longitudinal rib with deliberate
             // overlap; keep the connector narrow and above the arch crown.
             masonryBlock(x,side*inset*.5,springLow,springHigh,width,inset*.5+.075);
             ++assemblyStats.meshBlocks;
             ++assemblyStats.crownBlocks;
           }
         }
         // Short diagonal ridge segments break up the rectangular rhythm
         // without filling the open ceiling or introducing giant surfaces.
         for(int cross=0;cross<2;++cross){
           // v2.182: never position a decorative ridge outside the actual
           // lattice envelope when the bay is shallower than 0.48m.
           // Seat ridge ornaments on existing transverse ties, not
           // between them where they can appear suspended.
           const double depth=side*(inset+(farTie-inset)*(cross==0?0.0:1.0));
           for(int wing=-1;wing<=1;wing+=2){
             masonryBlock(wing*span*.43,depth,vaultLow,vaultHigh,.09,.13);
             ++assemblyStats.meshBlocks;++assemblyStats.crownBlocks;
           }
         }
       }
       // Springing supports are only generated for eligible, fully reserved
       // bays; all other architectural placements remain unchanged.
       // v2.59.259: seven individually tapered, depth-bearing voussoirs.
       // Their lower and upper edges trace a pointed Gothic profile rather
       // than a staircase of axis-aligned cubes. The springing stones overlap
       // the pier tops intentionally, while the complete mesh stays inside
       // the already validated crown clearance envelope.


       const double halfWidth=.19, halfDepth=.32; // deeper stone returns improve oblique-angle visibility
       auto crownRise=[](double x){
         return .50*(1.0-std::min(1.0,std::abs(x)/1.18));
       };
       // Crown stones and relief share untextured quad state.
       if(referenceDraw){countedBegin(GL_QUADS);}
       for(int segment=-3;segment<=3;++segment){
         const double center=segment*.34;
         const double x0=center-halfWidth, x1=center+halfWidth;
         const double z0=archBottom+crownRise(x0);
         const double z1=archBottom+crownRise(x1);
         const double y0=-halfDepth, y1=halfDepth;
         const double thickness=.29;
         const float tone=static_cast<float>(.35+.025*(3-std::abs(segment)));
         // Facade and rear have a sloping bottom and top, not square steps.
         glColor3f(tone,tone+.045f,tone+.10f);
         countedVertex3d(x0,z0,y0);countedVertex3d(x1,z1,y0);
         countedVertex3d(x1,z1+thickness,y0);countedVertex3d(x0,z0+thickness,y0);
         glColor3f(tone*.67f,tone*.74f,tone*.86f);
         countedVertex3d(x1,z1,y1);countedVertex3d(x0,z0,y1);
         countedVertex3d(x0,z0+thickness,y1);countedVertex3d(x1,z1+thickness,y1);
         glColor3f(tone*.78f,tone*.84f,tone*.92f);
         countedVertex3d(x0,z0,y1);countedVertex3d(x0,z0,y0);
         countedVertex3d(x0,z0+thickness,y0);countedVertex3d(x0,z0+thickness,y1);
         countedVertex3d(x1,z1,y0);countedVertex3d(x1,z1,y1);
         countedVertex3d(x1,z1+thickness,y1);countedVertex3d(x1,z1+thickness,y0);
         glColor3f(tone+.10f,tone+.12f,tone+.14f);
         countedVertex3d(x0,z0+thickness,y0);countedVertex3d(x1,z1+thickness,y0);
         countedVertex3d(x1,z1+thickness,y1);countedVertex3d(x0,z0+thickness,y1);
         // A second, narrower stone band outlines the pointed opening.
         // It follows the same profile and remains inside the crown envelope.
         const double reliefDepth=.025;
         const double reliefLow=z0+.035, reliefHigh=z1+.035;
         const float reliefTone=std::min(.70f,tone+.13f);
         glColor3f(reliefTone,reliefTone+.025f,reliefTone+.045f);
         countedVertex3d(x0,reliefLow,y0-reliefDepth);
         countedVertex3d(x1,reliefHigh,y0-reliefDepth);
         countedVertex3d(x1,reliefHigh+.075,y0-reliefDepth);
         countedVertex3d(x0,reliefLow+.075,y0-reliefDepth);
         assemblyStats.meshBlocks+=2;assemblyStats.crownBlocks+=2;
       }
       if(referenceDraw){countedEnd();}
       // Projecting keystone relief stays inside the crown's reserved XY/Z envelope.
       masonryBlock(0.0,0.0,archBottom+.46,archBottom+.77,.14,.24);
       // Keystone crest is a separate raised cap, not a giant flat slab.
       masonryBlock(0.0,0.0,archBottom+.70,archBottom+.79,.19,.26);
       assemblyStats.meshBlocks+=2;assemblyStats.crownBlocks+=2;
       if(!referenceDraw)countedEnd();
       if(crownTextured)glEnable(GL_TEXTURE_2D);
       glPopMatrix();
       } // draw-time A/B toggle; preserve placement reservation
       // Reserve every accepted component identically in both A/B modes.
       for(int k=0;k<2;++k){
         const auto& piece=pieces[k];
         placedArchitecturalDetails.push_back({{piece.x,piece.y},piece.radius,piece.bottom,piece.top,family,attachment});
       }
       placedArchitecturalDetails.push_back({assemblyCenter,archRadius,archBottom,archTop,family,attachment});
     }
   }
 }
 // v2.59.286: room-scale ribbed vault bays. Unlike the previous flat radial
 // lattice, each springing rib climbs from a wall-supported impost to a
 // high central boss. This is an open framework, not an opaque roof surface.
 // A/B hiding controls every new piece without changing world placement.
 unsigned roomVaults=0, roomVaultRibs=0, roomVaultPiers=0, roomVaultCrossRibs=0, roomVaultSkippedSpans=0;
 unsigned roomVaultBayStations=0, roomVaultPortalTransitions=0, roomVaultPortalTraceryPairs=0, roomVaultPointedCrowns=0, roomVaultRejectedStations=0;
 unsigned roomVaultPortalCandidates=0, roomVaultPortalFullHeight=0, roomVaultPortalNoSpandrel=0, roomVaultPortalInvalidPair=0;
 unsigned roomVaultPortalCornerAccents=0;
 unsigned roomVaultRejectedRays=0, roomVaultEligibleWalls=0;
 unsigned roomVaultLowHeadroom=0, roomVaultCeilingClearance=0, roomVaultPerimeterLinks=0;
 unsigned roomVaultOwnedBosses=0, roomVaultRejectedBosses=0;
 unsigned roomVaultDisconnectedBosses=0;
 if(!hideAssemblyMeshes){
   PrimitivePassScope vaultPass("vault_roof_geometry");
   const GLboolean vaultTextured=glIsEnabled(GL_TEXTURE_2D);
   glDisable(GL_TEXTURE_2D);
   // Blocks and rib courses share untextured quad state for this pass.
   // Open lazily so rejected/empty vaults submit nothing. Keep face colors,
   // vertex order and diagnostic depth/polygon state exactly as supplied.
   bool vaultBatchOpen=false;
   const auto beginVaultBatch=[&](){
     if(!vaultBatchOpen){countedBegin(GL_QUADS);vaultBatchOpen=true;}
   };
   auto vaultBlock=[&](sector::V a,sector::V b,double low,double high,double halfWidth){
     const sector::V d=b-a;
     const double length=std::sqrt(sector::len2(d));
     // Reject non-finite geometry before issuing any OpenGL vertices.
     // A NaN span or elevation previously bypassed the length/height
     // comparisons and could contaminate the entire cathedral draw pass.
     if(!std::isfinite(a.x)||!std::isfinite(a.y)||
        !std::isfinite(b.x)||!std::isfinite(b.y)||
        !std::isfinite(length)||length<.04||
        !std::isfinite(low)||!std::isfinite(high)||high<=low+.015||
        !std::isfinite(halfWidth)||halfWidth<=0.0||halfWidth>2.0)return false;
     const sector::V n{-d.y/length*halfWidth,d.x/length*halfWidth};
     const sector::V p[4]={a+n,b+n,b-n,a-n};
     beginVaultBatch();
     glColor3f(.46f,.44f,.40f);
     for(int i=0;i<4;++i)countedVertex3d(p[i].x,high,-p[i].y);
     glColor3f(.23f,.22f,.21f);
     for(int i=3;i>=0;--i)countedVertex3d(p[i].x,low,-p[i].y);
     for(int i=0;i<4;++i){const int j=(i+1)%4;
       glColor3f(i%2?.34f:.39f,i%2?.33f:.37f,i%2?.31f:.34f);
       countedVertex3d(p[i].x,high,-p[i].y);countedVertex3d(p[j].x,high,-p[j].y);
       countedVertex3d(p[j].x,low,-p[j].y);countedVertex3d(p[i].x,low,-p[i].y);}
     return true;
   };
   // v2.59.287: true sloping beam courses. The previous vaultBlock
   // extruded every curve segment from its LOWEST to HIGHEST endpoint,
   // creating a staircase of horizontal prisms and oversized end faces.
   // Here each cross section follows the curve at its own elevation.
   auto slopedVaultCourse=[&](sector::V a,sector::V b,double h0,double h1,double halfWidth,int courseIndex){
     const sector::V d=b-a;
     const double length=std::sqrt(sector::len2(d));
     // Reject invalid endpoints as well as invalid derived lengths: infinities
     // and NaNs must never reach glVertex, even in a partially built vault.
     if(!std::isfinite(a.x)||!std::isfinite(a.y)||
        !std::isfinite(b.x)||!std::isfinite(b.y)||
        !std::isfinite(length)||length<.04||
        !std::isfinite(halfWidth)||halfWidth<.04||halfWidth>2.0||
        !std::isfinite(h0)||!std::isfinite(h1)||
        std::abs(h1-h0)>length*3.0)return false;
     const sector::V n{-d.y/length*halfWidth,d.x/length*halfWidth};
     const sector::V corners[4]={a+n,a-n,b-n,b+n};
     const double heights[4]={h0,h0,h1,h1};
     constexpr double thickness=.125;
     // v2.59.290: individual stone courses with stable procedural tonal
     // variation. A darker soffit and pale arris improve depth readability.
     const float shade=(courseIndex%4==0)?1.10f:(courseIndex%4==2?.88f:1.0f);
     // v2.197: bounded per-course tonal modulation; stable across runs.
     const float courseTone=1.0f-.018f*float((courseIndex*7+3)%5);
     // All course details share draw state; retain face/color order in one batch.
     beginVaultBatch();
     glColor3f(.48f*shade*courseTone,.46f*shade*courseTone,.42f*shade*courseTone);
     for(int i=0;i<4;++i)countedVertex3d(corners[i].x,heights[i],-corners[i].y);
     glColor3f(.19f*shade,.18f*shade,.17f*shade);
     for(int i=3;i>=0;--i)countedVertex3d(corners[i].x,heights[i]-thickness,-corners[i].y);
     for(int i=0;i<4;++i){const int j=(i+1)%4;
       glColor3f((i%2?.31f:.40f)*shade,(i%2?.30f:.38f)*shade,(i%2?.28f:.35f)*shade);
       countedVertex3d(corners[i].x,heights[i],-corners[i].y);
       countedVertex3d(corners[j].x,heights[j],-corners[j].y);
       countedVertex3d(corners[j].x,heights[j]-thickness,-corners[j].y);
       countedVertex3d(corners[i].x,heights[i]-thickness,-corners[i].y);
     }
     // v2.189: Close the actual three-dimensional stone course at both ends.
     // The original sloping ribs had open end faces, making each joint appear
     // hollow when viewed obliquely from beneath the cathedral vault.
     glColor3f(.29f*shade,.28f*shade,.26f*shade);
     countedVertex3d(corners[0].x,heights[0],-corners[0].y);
     countedVertex3d(corners[1].x,heights[1],-corners[1].y);
     countedVertex3d(corners[1].x,heights[1]-thickness,-corners[1].y);
     countedVertex3d(corners[0].x,heights[0]-thickness,-corners[0].y);
     countedVertex3d(corners[3].x,heights[3],-corners[3].y);
     countedVertex3d(corners[2].x,heights[2],-corners[2].y);
     countedVertex3d(corners[2].x,heights[2]-thickness,-corners[2].y);
     countedVertex3d(corners[3].x,heights[3]-thickness,-corners[3].y);
     // v2.189: A slim projecting arris runs along each rib's sloped top.
     // This is a real raised masonry ridge, not a lighting-only overlay.
     // Its width stays within the main rib and its height is bounded by
     // the existing 0.72m ceiling clearance, avoiding roof penetration.
     const sector::V ridgeN=n*(.27);
     const sector::V ridgeCorners[4]={a+ridgeN,a-ridgeN,b-ridgeN,b+ridgeN};
     constexpr double ridgeRise=.028;
     glColor3f(.58f*shade,.55f*shade,.50f*shade);
     for(int i=0;i<4;++i)countedVertex3d(ridgeCorners[i].x,heights[i]+ridgeRise,-ridgeCorners[i].y);
     glColor3f(.32f*shade,.30f*shade,.28f*shade);
     for(int i=0;i<4;++i){const int j=(i+1)%4;
       countedVertex3d(ridgeCorners[i].x,heights[i]+ridgeRise,-ridgeCorners[i].y);
       countedVertex3d(ridgeCorners[j].x,heights[j]+ridgeRise,-ridgeCorners[j].y);
       countedVertex3d(ridgeCorners[j].x,heights[j],-ridgeCorners[j].y);
       countedVertex3d(ridgeCorners[i].x,heights[i],-ridgeCorners[i].y);
     }
     // v2.190: Shallow stone chamfer beneath the rib's two long arrises.
     // The lip stays within the rib's footprint and below the roof line;
     // unlike a broad ceiling slab it cannot bridge an open portal.
     const sector::V inset=n*(.72);
     const sector::V soffitCorners[4]={a+inset,a-inset,b-inset,b+inset};
     constexpr double soffitDrop=.024;
     glColor3f(.34f*shade,.32f*shade,.29f*shade);
     for(int i=0;i<4;++i)countedVertex3d(soffitCorners[i].x,heights[i]-thickness-soffitDrop,-soffitCorners[i].y);
     glColor3f(.25f*shade,.24f*shade,.22f*shade);
     // v2.192: edges 1->2 and 3->0 run ALONG the rib. The old
     // 0->1 / 2->3 loop only capped the two ends, leaving the
     // underside chamfer's long sides open and invisible from below.
     for(int edgeIndex=1;edgeIndex<4;edgeIndex+=2){
       const int j=(edgeIndex+1)%4;
       countedVertex3d(soffitCorners[edgeIndex].x,heights[edgeIndex]-thickness,-soffitCorners[edgeIndex].y);
       countedVertex3d(soffitCorners[j].x,heights[j]-thickness,-soffitCorners[j].y);
       countedVertex3d(soffitCorners[j].x,heights[j]-thickness-soffitDrop,-soffitCorners[j].y);
       countedVertex3d(soffitCorners[edgeIndex].x,heights[edgeIndex]-thickness-soffitDrop,-soffitCorners[edgeIndex].y);
     }
     // v2.193: seal both transverse ends of the lowered soffit.
     // These short caps are bounded to the individual stone course; they
     // prevent a hollow underside at voussoir joints without spanning bays.
     glColor3f(.27f*shade,.26f*shade,.24f*shade);
     for(int end=0;end<2;++end){
       const int left=end==0?0:3;
       const int right=end==0?1:2;
       countedVertex3d(soffitCorners[left].x,heights[left]-thickness,-soffitCorners[left].y);
       countedVertex3d(soffitCorners[right].x,heights[right]-thickness,-soffitCorners[right].y);
       countedVertex3d(soffitCorners[right].x,heights[right]-thickness-soffitDrop,-soffitCorners[right].y);
       countedVertex3d(soffitCorners[left].x,heights[left]-thickness-soffitDrop,-soffitCorners[left].y);
     }
     // v2.192: two continuous narrow under-rib arrises. Their endpoints
     // follow each curved segment; they do not bridge between bays.
     // Both sit below the existing soffit, so they remain visible from
     // the cathedral floor without extending into door apertures.
     constexpr double arrisWidth=.10;
     constexpr double arrisDrop=.016;
     glColor3f(.41f*shade,.39f*shade,.35f*shade);
     for(int side=-1;side<=1;side+=2){
       const sector::V outer=n*(double(side)*.72);
       const sector::V inner=n*(double(side)*(.72-arrisWidth));
       const sector::V p0=a+outer,p1=a+inner,p2=b+inner,p3=b+outer;
       countedVertex3d(p0.x,h0-thickness-soffitDrop-arrisDrop,-p0.y);
       countedVertex3d(p1.x,h0-thickness-soffitDrop-arrisDrop,-p1.y);
       countedVertex3d(p2.x,h1-thickness-soffitDrop-arrisDrop,-p2.y);
       countedVertex3d(p3.x,h1-thickness-soffitDrop-arrisDrop,-p3.y);
     }
     // v2.194: give the two projecting underside arrises real side faces.
     // Earlier strips were zero-thickness quads and disappeared edge-on.
     // Each face is confined to the current course and the existing drop.
     glColor3f(.23f*shade,.22f*shade,.20f*shade);
     for(int side=-1;side<=1;side+=2){
       for(double fraction : {.72, .72-arrisWidth}){
         const sector::V offset=n*(double(side)*fraction);
         const sector::V p0=a+offset,p1=b+offset;
         countedVertex3d(p0.x,h0-thickness-soffitDrop,-p0.y);
         countedVertex3d(p1.x,h1-thickness-soffitDrop,-p1.y);
         countedVertex3d(p1.x,h1-thickness-soffitDrop-arrisDrop,-p1.y);
         countedVertex3d(p0.x,h0-thickness-soffitDrop-arrisDrop,-p0.y);
       }
     }
     // v2.195: close both transverse ends of the projecting arris strips.
     // This completes the narrow masonry profile without adding bay-wide
     // geometry or interfering with door apertures.
     glColor3f(.29f*shade,.275f*shade,.25f*shade);
     for(int side=-1;side<=1;side+=2){
       const sector::V outer=n*(double(side)*.72);
       const sector::V inner=n*(double(side)*(.72-arrisWidth));
       for(int end=0;end<2;++end){
         const sector::V center=end==0?a:b;
         const double height=end==0?h0:h1;
         const sector::V p0=center+outer,p1=center+inner;
         countedVertex3d(p0.x,height-thickness-soffitDrop,-p0.y);
         countedVertex3d(p1.x,height-thickness-soffitDrop,-p1.y);
         countedVertex3d(p1.x,height-thickness-soffitDrop-arrisDrop,-p1.y);
         countedVertex3d(p0.x,height-thickness-soffitDrop-arrisDrop,-p0.y);
       }
     }
     // v2.196: subtle transverse mortar seams across the lowered soffit.
     // These are coplanar surface markings inside the existing rib footprint,
     // not new wall or doorway geometry. One seam every third course.
     if(courseIndex>0 && courseIndex%3==0 && length>.12){
       constexpr double seamFraction=.022;
       const double boundedFraction=std::min({seamFraction,.012/length,.08});
       const sector::V seamEnd=a+(b-a)*boundedFraction;
       const double seamHeight=h0+(h1-h0)*boundedFraction;
       const sector::V left0=a-n*.58, right0=a+n*.58;
       const sector::V left1=seamEnd-n*.58, right1=seamEnd+n*.58;
       glColor3f(.15f*shade,.145f*shade,.135f*shade);
       countedVertex3d(left0.x,h0-thickness-soffitDrop-.001,-left0.y);
       countedVertex3d(right0.x,h0-thickness-soffitDrop-.001,-right0.y);
       countedVertex3d(right1.x,seamHeight-thickness-soffitDrop-.001,-right1.y);
       countedVertex3d(left1.x,seamHeight-thickness-soffitDrop-.001,-left1.y);
     }
     // v2.198: carved, non-structural Gothic rib finish. Every detail is
     // bounded to its own voussoir, so no free-floating cross-bay geometry.
     // Light-catching side chamfers add depth without changing collision.
     const double bevelWidth=std::min(halfWidth*.16,.035);
     const double bevelDrop=.018;
     for(int side=-1;side<=1;side+=2){
       const sector::V outer=n*double(side);
       const sector::V inner=n*(double(side)*(1.0-bevelWidth/halfWidth));
       const sector::V a0=a+outer,a1=a+inner,b0=b+outer,b1=b+inner;
       glColor3f(side>0?.48f*shade:.29f*shade,side>0?.45f*shade:.28f*shade,side>0?.40f*shade:.26f*shade);
       countedVertex3d(a0.x,h0-thickness+bevelDrop,-a0.y);
       countedVertex3d(b0.x,h1-thickness+bevelDrop,-b0.y);
       countedVertex3d(b1.x,h1-thickness,-b1.y);
       countedVertex3d(a1.x,h0-thickness,-a1.y);
     }
     // Narrow recessed joint at the beginning of every fourth course.
     // Offset below the side face to avoid coplanar z-fighting.
     if(courseIndex>0 && courseIndex%4==0 && length>.20){
       const double jointSpan=std::min(.016,length*.055);
       const double t=jointSpan/length;
       const sector::V ahead=a+d*t;
       glColor3f(.115f*shade,.11f*shade,.105f*shade);
       for(int side=-1;side<=1;side+=2){
         const sector::V edge=n*(double(side)*1.008);
         const sector::V start=a+edge,finish=ahead+edge;
         countedVertex3d(start.x,h0-.014,-start.y);
         countedVertex3d(finish.x,h0+(h1-h0)*t-.014,-finish.y);
         countedVertex3d(finish.x,h0+(h1-h0)*t-thickness+.014,-finish.y);
         countedVertex3d(start.x,h0-thickness+.014,-start.y);
       }
     }
     // Alternating thin highlight on the under-rib dressed edge, with
     // deterministic tone so procedural seeds remain reproducible.
     if(courseIndex%2==0){
       const sector::V edge=n*.56;
       const sector::V start=a+edge,finish=b+edge;
       glColor3f(.46f*shade,.43f*shade,.38f*shade);
       countedVertex3d(start.x,h0-thickness-soffitDrop-.002,-start.y);
       countedVertex3d(finish.x,h1-thickness-soffitDrop-.002,-finish.y);
       const sector::V startIn=a+n*.53,finishIn=b+n*.53;
       countedVertex3d(finishIn.x,h1-thickness-soffitDrop-.002,-finishIn.y);
       countedVertex3d(startIn.x,h0-thickness-soffitDrop-.002,-startIn.y);
     }
     // v2.199: dressed central spine, recessed within the existing rib
     // footprint. Its side cheeks and broken course accents make the vault
     // legible from below without adding bay-spanning roof slabs.
     if(halfWidth>=.10 && length>=.16){
       const double spineHalf=std::min(halfWidth*.23,.075);
       const sector::V left=n*(spineHalf/halfWidth);
       const sector::V right=left*(-1.0);
       const double base0=h0-thickness-soffitDrop-.002;
       const double base1=h1-thickness-soffitDrop-.002;
       constexpr double spineDrop=.011;
       glColor3f(.39f*shade,.37f*shade,.33f*shade);
       countedVertex3d((a+left).x,base0-spineDrop,-(a+left).y);
       countedVertex3d((b+left).x,base1-spineDrop,-(b+left).y);
       countedVertex3d((b+right).x,base1-spineDrop,-(b+right).y);
       countedVertex3d((a+right).x,base0-spineDrop,-(a+right).y);
       for(int side=-1;side<=1;side+=2){
         const sector::V offset=n*(double(side)*spineHalf/halfWidth);
         glColor3f(side>0?.27f*shade:.33f*shade,side>0?.26f*shade:.31f*shade,.25f*shade);
         countedVertex3d((a+offset).x,base0,-(a+offset).y);
         countedVertex3d((b+offset).x,base1,-(b+offset).y);
         countedVertex3d((b+offset).x,base1-spineDrop,-(b+offset).y);
         countedVertex3d((a+offset).x,base0-spineDrop,-(a+offset).y);
       }
       // End-grain accents occur on alternate voussoirs only; bounded
       // longitudinally and raised above the rib's lowest profile.
       if(courseIndex%2==1){
         const double t=std::min(.07,.014/length);
         const sector::V end=a+(b-a)*t;
         const double endHeight=base0+(base1-base0)*t;
         glColor3f(.19f*shade,.18f*shade,.17f*shade);
         countedVertex3d((a+left).x,base0-spineDrop-.0005,-(a+left).y);
         countedVertex3d((a+right).x,base0-spineDrop-.0005,-(a+right).y);
         countedVertex3d((end+right).x,endHeight-spineDrop-.0005,-(end+right).y);
         countedVertex3d((end+left).x,endHeight-spineDrop-.0005,-(end+left).y);
       }
     }
     // v2.191: carved voussoir joints along both exposed side faces.
     // Inset into each existing course so no free-standing slab can cross
     // an opening. Draw only at spaced joints to avoid visual noise.
     if(courseIndex>0 && courseIndex%3==0 && length>.12){
       constexpr double jointDepth=.009;
       constexpr double jointLength=.018;
       const double boundedJointLength=std::min(jointLength,length*.08);
       const sector::V forward=d*(boundedJointLength/length);
       const sector::V leftOffset=n*(1.0+jointDepth/std::max(halfWidth,.01));
       glColor3f(.13f*shade,.125f*shade,.12f*shade);
       for(int side=-1;side<=1;side+=2){
         const sector::V sideA=a+leftOffset*double(side);
         const sector::V sideB=sideA+forward;
         const double rise=(h1-h0)*(boundedJointLength/length);
         countedVertex3d(sideA.x,h0-.008,-sideA.y);
         countedVertex3d(sideB.x,h0+rise-.008,-sideB.y);
         countedVertex3d(sideB.x,h0+rise-thickness+.008,-sideB.y);
         countedVertex3d(sideA.x,h0-thickness+.008,-sideA.y);
       }
     }
     return true;
   };

   // v2.247: A 24-course half-arch of length 1.0 has ~0.042-unit courses.
   // The previous 0.08 minimum silently rejected the shorter 2–3.84-unit
   // transverse spans that the bay selection explicitly permits. Match the
   // draw/preflight minimum at 0.04 so these complete short arches render.
   // Preflight every curved course before drawing any of them. A 24-course
   // half-arch can otherwise draw its early stones and fail on a later course,
   // leaving precisely the unsupported fragments visible in cathedral views.
   auto completeCurvedRib=[&](sector::V from,sector::V to,double spring,double apex,double halfWidth){
     constexpr int segments=24;
     const double span2=sector::len2(to-from);
     if(!std::isfinite(from.x)||!std::isfinite(from.y)||
        !std::isfinite(to.x)||!std::isfinite(to.y)||
        !std::isfinite(span2)||!std::isfinite(spring)||!std::isfinite(apex)||
        !std::isfinite(halfWidth)||span2<.0025||apex<=spring||
        halfWidth<.04||halfWidth>2.0)return false;
     for(int k=0;k<segments;++k){
       const double t0=double(k)/segments,t1=double(k+1)/segments;
       const sector::V a=from+(to-from)*t0,b=from+(to-from)*t1;
       const double length=std::sqrt(sector::len2(b-a));
       const double h0=spring+(apex-spring)*std::sin(t0*1.5707963267948966);
       const double h1=spring+(apex-spring)*std::sin(t1*1.5707963267948966);
       const double springWeight=1.0-.14*std::sin((t0+t1)*.7853981633974483);
       const double width=halfWidth*springWeight;
       // The preflight lambda is declared outside the per-room loop.
       // The caller bounds apex below its room ceiling; validate courses
       // against that supplied crown rather than an out-of-scope vaultRoom.
       if(!std::isfinite(length)||length<.04||!std::isfinite(h0)||
          !std::isfinite(h1)||h0>apex+.01||h1>apex+.01||
          std::abs(h1-h0)>length*3.0||
          !std::isfinite(width)||width<.04||width>2.0)return false;
     }
     return true;
   };
   auto curvedVaultRib=[&](sector::V from,sector::V to,double spring,double apex,double halfWidth){
     constexpr int segments=24;
     // Validate the complete arch before any OpenGL submissions. Otherwise
     // an invalid later course can leave a visible, disconnected half-rib.
     const double span2=sector::len2(to-from);
     if(!std::isfinite(from.x)||!std::isfinite(from.y)||
        !std::isfinite(to.x)||!std::isfinite(to.y)||
        !std::isfinite(spring)||!std::isfinite(apex)||
        !std::isfinite(halfWidth)||span2<.0025||
        apex<=spring||halfWidth<=0.0)return 0u;
     if(!completeCurvedRib(from,to,spring,apex,halfWidth))return 0u;
     unsigned count=0;
     for(int k=0;k<segments;++k){
       const double t0=double(k)/segments,t1=double(k+1)/segments;
       const sector::V a=from+(to-from)*t0,b=from+(to-from)*t1;
       const double h0=spring+(apex-spring)*std::sin(t0*1.5707963267948966);
       const double h1=spring+(apex-spring)*std::sin(t1*1.5707963267948966);
       // Slightly fuller spring courses visually anchor the arch in its
       // supporting wall, with a gradual transition toward the crown.
       const double springWeight=1.0-.14*std::sin((t0+t1)*.7853981633974483);
       if(slopedVaultCourse(a,b,h0,h1,halfWidth*springWeight,k))++count;
     }
     return count;
   };
   for(size_t roomIndex=0;roomIndex<w.rooms.size();++roomIndex){
     const auto& vaultRoom=w.rooms[roomIndex];
     if(vaultRoom.walls.size()<4 || vaultRoom.walls.size()>12)continue;
     sector::V center{0,0};
     for(const auto& edge:vaultRoom.walls)center=center+edge.a;
     center=center*(1.0/vaultRoom.walls.size());
     if(sector::len2(center-p)>95.0*95.0 ||
        sector::locate(w,center)!=static_cast<int>(roomIndex) ||
        vaultRoom.ceil-vaultRoom.floorAt(center)<3.60)continue;
     double shortest=1e10,longest=0;
     for(const auto& edge:vaultRoom.walls){
       const double length=std::sqrt(sector::len2(edge.b-edge.a));
       shortest=std::min(shortest,length);longest=std::max(longest,length);
     }
     if(shortest<2.5 || longest<4.0)continue;
     // v2.59.291: the old crown was only 0.19 below the opaque ceiling.
     // With a 0.125-thick beam and shallow camera pitch it could disappear
     // into the roof depth plane. Keep the entire structural silhouette below
     // the roof, but above normal player/door traversal headroom.
     const double headroom=vaultRoom.ceil-vaultRoom.floorAt(center);
     if(headroom<4.15){++roomVaultLowHeadroom;continue;}
     const double apex=vaultRoom.ceil-.72;
     // v2.267: reserve enough vertical travel for the proportional
     // transverse arches. The old apex-1.25 spring capped every arch
     // at about 1.13 units, silently defeating v2.266's 1.65-unit
     // Gothic rise. Maintain the original 2.65-unit walking clearance.
     const double spring=std::max(vaultRoom.floorAt(center)+2.65,apex-1.90);
     if(apex-spring<.55){++roomVaultLowHeadroom;continue;}
     ++roomVaultCeilingClearance;
     unsigned ribs=0;
     std::vector<sector::V> springPoints;
     // At each suitable boundary, support the vault at a real wall pier.
     // Skip portal edges entirely: no impost or pilaster can obstruct a door.
     for(size_t supportWall=0;supportWall<vaultRoom.walls.size();++supportWall){
       const auto& edge=vaultRoom.walls[supportWall];
       // Closed doors can have no neighbor; their wall still owns an aperture.
       if(isDoorWall(roomIndex,supportWall,game.doors))continue;
       const sector::V d=edge.b-edge.a;
       const double edgeLength=std::sqrt(sector::len2(d));
       if(edgeLength<2.5 || edge.neighbor>=0)continue;
       const sector::V mid=(edge.a+edge.b)*.5;
       const sector::V toward=center-mid;
       const double inwardLength=std::sqrt(sector::len2(toward));
       if(inwardLength<1.25)continue;
       // Anchor perpendicular to the wall, including oblique gallery bays.
       // A center-directed offset can leave a gap and shift the bearing
       // sideways away from the rib foot on irregular room boundaries.
       sector::V bearingNormal{-d.y/edgeLength,d.x/edgeLength};
       if(bearingNormal.x*toward.x+bearingNormal.y*toward.y<0.0)
         bearingNormal=bearingNormal*(-1.0);
       if(!cathedral::continuousBearing(cathedral::bearingInset,cathedral::pierHalfDepth,
                                       cathedral::impostInset,cathedral::capitalHalfDepth)){
         ++roomVaultRejectedRays;continue;
       }
       const sector::V pier=mid+bearingNormal*cathedral::bearingInset;
       const sector::V impost=mid+bearingNormal*cathedral::impostInset;
       // Narrow wall-attached pier with a capital, stopping above walk height.
       // v2.59.290: even midpoint ribs must stay within the owning
       // polygon; concave rooms previously only validated extra stations.
       bool safeRay=sector::locate(w,impost)==static_cast<int>(roomIndex);
       for(int sample=1;safeRay && sample<=15;++sample){
         const sector::V q=impost+(center-impost)*(double(sample)/16.0);
         if(sector::locate(w,q)!=static_cast<int>(roomIndex))safeRay=false;
       }
       if(!safeRay){++roomVaultRejectedRays;continue;}
       ++roomVaultEligibleWalls;
       const sector::V along=d*(.18/edgeLength);
       const double base=std::max(vaultRoom.floorAt(pier)+.10,spring-1.12);
       if(!cathedral::verticalBearing(base,spring,spring-.16,spring+.04,spring-.125,spring)){
         ++roomVaultRejectedRays;continue;
       }
       // Preflight the entire diagonal before drawing the wall pier. A valid
       // shaft with a rejected rib otherwise becomes a disconnected support,
       // and its anchor could still be used by later ceiling construction.
       if(!completeCurvedRib(impost,center,spring,apex,.09)){
         ++roomVaultRejectedRays;
         continue;
       }
       // A wall springing is a real load-bearing element, not an optional
       // ornament. Never emit its capital, ribs, or boss-support anchor if
       // the shaft itself cannot be submitted (e.g. too little clearance).
       if(!vaultBlock(pier-along,pier+along,base,spring,cathedral::pierHalfDepth)){
         ++roomVaultRejectedRays;
         continue;
       }
       ++roomVaultPiers;
       vaultBlock(pier-along*1.5,pier+along*1.5,spring-.16,spring+.04,cathedral::capitalHalfDepth);
       // Distinguish solid Gothic masonry from colored decorative overlays.
       glColor3f(.43f,.41f,.38f);
       // Do not place a limestone bead on a rejected load-bearing rib.
       // The decorative course must follow an actually completed 24-stone span.
       const unsigned wallDiagonalCourses=curvedVaultRib(impost,center,spring,apex,.09);
       ribs+=wallDiagonalCourses;
       // Only fully submitted diagonal ribs may act as vault support anchors.
       // A failed submission must not introduce a disconnected spring point.
       if(wallDiagonalCourses!=24){
         ++roomVaultRejectedRays;
         continue;
       }
       // v2.248: valid 0.055 half-width keeps the tapered bead above the
       // 0.04 course-width threshold; earlier 0.028 was always rejected.
       // v2.115: a narrow limestone bead runs along the underside of the
       // structural diagonal rib. The offset keeps it visible below the
       // dark load-bearing course without introducing a new free span.
       // Its endpoints inherit the already validated solid-wall-to-center ray.
       glColor3f(.67f,.63f,.55f);
       if(wallDiagonalCourses==24)
         ribs+=curvedVaultRib(impost,center,spring-.075,apex-.075,.055);
       glColor3f(.43f,.41f,.38f);
       // Restored compact wall-attached stone capital, not a large assembly.
       if(vaultBlock(pier-along*1.75,pier+along*1.75,
                     spring-.22,spring+.06,.19))++ribs;
       // Layered engaged capital: only on validated solid-wall supports.
       // Never spans a portal or extends below the original pier base.
       if(spring-base>.38){
        vaultBlock(pier-along*1.90,pier+along*1.90,spring-.30,spring-.245,.245);
        vaultBlock(pier-along*1.70,pier+along*1.70,spring-.10,spring-.055,.225);
       }
       // v2.268: stepped corbel transition between the engaged wall pier
       // and the diagonal vault spring. The narrow tiers stay on the solid
       // wall, above the walk envelope and away from portal edges.
       if(spring-base>.48){
         glColor3f(.56f,.53f,.48f);
         vaultBlock(pier-along*1.55,pier+along*1.55,spring-.47,spring-.425,.195);
         vaultBlock(pier-along*1.38,pier+along*1.38,spring-.425,spring-.385,.18);
         glColor3f(.43f,.41f,.38f);
       }
       // v2.273: paired recessed impost courses emphasize the actual
       // wall-to-vault bearing joint rather than a floating doorway lintel.
       // Both sit on the previously accepted solid-wall pier and remain
       // below the vault spring, with a shadow gap between the bands.
       if(spring-base>.60){
         glColor3f(.64f,.60f,.53f);
         vaultBlock(pier-along*1.58,pier+along*1.58,
                    spring-.365,spring-.322,.205);
         glColor3f(.33f,.32f,.30f);
         vaultBlock(pier-along*1.44,pier+along*1.44,
                    spring-.315,spring-.272,.202);
         glColor3f(.43f,.41f,.38f);
       }
       // v2.269: an engaged pier should read as a continuous architectural
       // column rather than a single unbroken rectangle. Add three short,
       // separated ashlar collar courses to the *validated solid wall pier*.
       // Keep each band above the walking envelope and below the spring;
       // never construct these on portal edges or unsupported rib stations.
       if(spring-base>.82){
         const double pierHeight=spring-base;
         for(int collar=0;collar<3;++collar){
           const double collarLow=base+pierHeight*(.22+.22*collar);
           const double collarHigh=std::min(collarLow+.055,spring-.31);
           if(collarHigh>collarLow+.025){
             vaultBlock(pier-along*1.22,pier+along*1.22,
                        collarLow,collarHigh,.178);
           }
         }
       }
       // v2.270: paired engaged shaft flutes, in two staggered vertical
       // courses. These are wall-attached stone reliefs, not freestanding
       // columns; both are gated by the already accepted load-bearing pier.
       // Keep the flutes below the corbel and inside the shaft envelope.
       if(spring-base>.78){
         glColor3f(.60f,.57f,.52f);
         const double shaftMid=base+(spring-base)*.49;
         for(int side=-1;side<=1;side+=2){
           const sector::V fluteCenter=pier+along*(side*.52);
           const bool lowerFlute=vaultBlock(fluteCenter-along*.24,fluteCenter+along*.24,
                      base+.13,shaftMid-.025,.17);
           if(lowerFlute && spring-.51>shaftMid+.025+.04)
             vaultBlock(fluteCenter-along*.24,fluteCenter+along*.24,
                        shaftMid+.025,spring-.51,.17);
         }
         glColor3f(.43f,.41f,.38f);
       }
       // v2.274: recessed central stone fillet breaks up the otherwise flat
       // engaged pier shaft. Keep it within the accepted pier footprint and
       // below the corbel; a failed pier never reaches this branch.
       if(spring-base>.92){
         const double filletLow=base+.18;
         const double filletHigh=spring-.57;
         if(filletHigh>filletLow+.08){
           glColor3f(.31f,.30f,.29f);
           vaultBlock(pier-along*.12,pier+along*.12,filletLow,filletHigh,.055);
           glColor3f(.70f,.66f,.58f);
           vaultBlock(pier+along*.29,pier+along*.40,filletLow,filletHigh,.055);
           glColor3f(.43f,.41f,.38f);
         }
       }
       // v2.279: contrasting narrow stone reveals at the foot and
       // shoulder of each accepted wall pier. Height-clamped to avoid
       // inverted blocks on shorter procedural rooms.
       if(spring-base>.95){
         const double revealBottom=base+.11;
         const double revealTop=spring-.61;
         if(revealTop>revealBottom+.15){
           glColor3f(.66f,.61f,.53f);
           vaultBlock(pier-along*.95,pier+along*.95,revealBottom,revealBottom+.045,.16);
           glColor3f(.35f,.34f,.33f);
           vaultBlock(pier-along*.95,pier+along*.95,revealTop-.045,revealTop,.16);
           glColor3f(.43f,.41f,.38f);
         }
       }
       // v2.275: two slim, full-height engaged colonnettes give the primary
       // pier a recognizable clustered Gothic silhouette. They are placed
       // only after its solid-wall support and diagonal vault rib succeed.
       if(spring-base>.96){
         const double colonetteLow=base+.20;
         const double colonetteHigh=spring-.52;
         if(colonetteHigh>colonetteLow+.12){
           glColor3f(.63f,.59f,.52f);
           for(int side=-1;side<=1;side+=2){
             const sector::V shaft=pier+along*(side*.78);
             // Only decorate a successfully submitted shaft; otherwise
             // the capital and pedestal can float beside the wall.
             const bool shaftPlaced=vaultBlock(shaft-along*.19,shaft+along*.19,
                                 colonetteLow,colonetteHigh,.095);
             if(shaftPlaced){
               vaultBlock(shaft-along*.25,shaft+along*.25,
                          colonetteHigh-.065,colonetteHigh+.015,.12);
               // Two stepped pedestal courses tie the slender shaft back to
               // the larger engaged pier, without spanning the doorway.
               vaultBlock(shaft-along*.28,shaft+along*.28,
                          colonetteLow-.045,colonetteLow+.035,.13);
               vaultBlock(shaft-along*.34,shaft+along*.34,
                          colonetteLow-.095,colonetteLow-.035,.15);
               // v2.279: three height-proportional ashlar courses on the
               // primary colonnettes, matching intermediate Gothic bays.
               // Draw only after the load-bearing shaft was accepted.
               const double shaftHeight=colonetteHigh-colonetteLow;
               for(int course=1;course<=3;++course){
                 const double courseZ=colonetteLow+shaftHeight*(double(course)/4.0);
                 const double collarHalfHeight=std::min(.035,shaftHeight*.045);
                 glColor3f(.72f,.67f,.58f);
                 vaultBlock(shaft-along*.255,shaft+along*.255,
                            courseZ-collarHalfHeight,courseZ+collarHalfHeight,.12);
               }
               glColor3f(.63f,.59f,.52f);
               // v2.277: bridge the offset colonette back to its actual
               // load-bearing pier. Without these short transverse ties the
               // side shafts appear suspended beside the main column.
               // Both ties stay within this validated solid-wall bay.
               const sector::V tieMid=(shaft+pier)*.5;
               vaultBlock(tieMid-along*.32,tieMid+along*.32,
                          colonetteLow-.045,colonetteLow+.035,.105);
               vaultBlock(tieMid-along*.32,tieMid+along*.32,
                          colonetteHigh-.065,colonetteHigh+.015,.105);
             }
           }
           glColor3f(.43f,.41f,.38f);
         }
       }
       // v2.114: articulated vault-support shafts. Horizontal limestone
       // courses and a contrasting impost band make the wall-to-vault load
       // path legible from the nave. Keep all relief inside the existing
       // solid-wall support envelope and above the walking clearance.
       if(spring-base>.65){
        const double courseBottom=std::max(base+.12,spring-.84);
        for(int course=0;course<3;++course){
         const double z=courseBottom+course*.20;
         if(z+.045>=spring-.32)break;
         glColor3f(.52f,.49f,.45f);
         vaultBlock(pier-along*1.14,pier+along*1.14,z,z+.045,.175);
        }
        glColor3f(.68f,.63f,.55f);
        vaultBlock(pier-along*1.68,pier+along*1.68,spring-.39,spring-.34,.215);
        glColor3f(.43f,.41f,.38f);
       }
       springPoints.push_back(impost);
       // v2.59.289: long uninterrupted walls need several evenly spaced
       // structural bays, not one isolated pier at the midpoint. Limit the
       // count and keep every additional station away from wall endpoints.
       const int bayStations=std::clamp(static_cast<int>(edgeLength/5.5),1,4);
       for(int station=1;station<bayStations;++station){
         // The primary springing already owns the midpoint of this wall.
         if(2*station==bayStations)continue;
         const double t=double(station)/bayStations;
         const sector::V wallPoint=edge.a+d*t;
         const sector::V toCenter=center-wallPoint;
         const double reach=std::sqrt(sector::len2(toCenter));
         if(reach<1.25){++roomVaultRejectedStations;continue;}
         const sector::V stationPier=wallPoint+bearingNormal*cathedral::bearingInset;
         const sector::V stationImpost=wallPoint+bearingNormal*cathedral::impostInset;
         // Check ownership at the spring and along the complete diagonal.
         bool contained=sector::locate(w,stationImpost)==static_cast<int>(roomIndex);
         for(int sample=1;contained && sample<=7;++sample){
           const sector::V q=stationImpost+(center-stationImpost)*(double(sample)/8.0);
           if(sector::locate(w,q)!=static_cast<int>(roomIndex))contained=false;
         }
         if(!contained){++roomVaultRejectedStations;continue;}
         // v2.264: intermediate stations need the same complete structural
         // preflight as primary wall springings. Otherwise their capitals and
         // pier courses can remain visible beneath an absent diagonal rib.
         if(!completeCurvedRib(stationImpost,center,spring,apex,.085)){
           ++roomVaultRejectedStations;continue;
         }
         const double stationBase=std::max(vaultRoom.floorAt(stationPier)+.10,spring-1.12);
         if(!cathedral::verticalBearing(stationBase,spring,spring-.16,spring+.04,spring-.125,spring)){
           ++roomVaultRejectedStations;continue;
         }
         if(!vaultBlock(stationPier-along,stationPier+along,stationBase,spring,cathedral::pierHalfDepth)){
           ++roomVaultRejectedStations;continue;
         }
         ++roomVaultPiers;
         vaultBlock(stationPier-along*1.5,stationPier+along*1.5,spring-.16,spring+.04,cathedral::capitalHalfDepth);
         // Architectural Renaissance: restored layered carved capitals at
         // validated solid-wall stations. All tiers stay at spring height.
         if(spring-stationBase>.35){
          vaultBlock(stationPier-along*1.8,stationPier+along*1.8,spring-.25,spring-.19,.235);
          vaultBlock(stationPier-along*1.65,stationPier+along*1.65,spring-.13,spring-.075,.24);
         }
         // v2.268: carry the same stepped corbel language to the
         // intermediate wall stations; these stations are solid-wall only.
         if(spring-stationBase>.48){
          glColor3f(.56f,.53f,.48f);
          vaultBlock(stationPier-along*1.55,stationPier+along*1.55,spring-.47,spring-.425,.195);
          vaultBlock(stationPier-along*1.38,stationPier+along*1.38,spring-.425,spring-.385,.18);
          glColor3f(.43f,.41f,.38f);
         }
         // v2.273: carry the same layered impost language onto
         // intermediate, fully validated wall-to-vault stations.
         if(spring-stationBase>.60){
           glColor3f(.64f,.60f,.53f);
           vaultBlock(stationPier-along*1.58,stationPier+along*1.58,
                      spring-.365,spring-.322,.205);
           glColor3f(.33f,.32f,.30f);
           vaultBlock(stationPier-along*1.44,stationPier+along*1.44,
                      spring-.315,spring-.272,.202);
           glColor3f(.43f,.41f,.38f);
         }
         // v2.272: give intermediate supports the same three ashlar collars
         // as primary piers. Each collar stays below the springing corbels.
         if(spring-stationBase>.82){
           const double stationHeight=spring-stationBase;
           for(int collar=0;collar<3;++collar){
             const double low=stationBase+stationHeight*(.22+.22*collar);
             const double high=std::min(low+.055,spring-.31);
             if(high>low+.025)
               vaultBlock(stationPier-along*1.22,stationPier+along*1.22,
                          low,high,.178);
           }
         }
         // v2.270: match the paired fluted shaft relief at every validated
         // intermediate Gothic station; never attach to portal spans.
         if(spring-stationBase>.78){
          glColor3f(.60f,.57f,.52f);
          const double shaftMid=stationBase+(spring-stationBase)*.49;
          for(int side=-1;side<=1;side+=2){
           const sector::V fluteCenter=stationPier+along*(side*.52);
           const double lowerEnd=shaftMid-.025;
           const double upperStart=shaftMid+.025;
           const double upperEnd=spring-.51;
           // v2.272: never submit inverted/degenerate shaft courses;
           // attach the upper flute only to an accepted lower flute.
           if(lowerEnd>stationBase+.13+.04){
             const bool lowerFlute=vaultBlock(fluteCenter-along*.24,fluteCenter+along*.24,
                                            stationBase+.13,lowerEnd,.17);
             if(lowerFlute && upperEnd>upperStart+.04)
               vaultBlock(fluteCenter-along*.24,fluteCenter+along*.24,
                          upperStart,upperEnd,.17);
           }
          }
          glColor3f(.43f,.41f,.38f);
         }
         // v2.274: repeat the recessed fillet and illuminated edge on
         // intermediate piers, using their independently validated base.
         if(spring-stationBase>.92){
           const double filletLow=stationBase+.18;
           const double filletHigh=spring-.57;
           if(filletHigh>filletLow+.08){
             glColor3f(.31f,.30f,.29f);
             vaultBlock(stationPier-along*.12,stationPier+along*.12,filletLow,filletHigh,.055);
             glColor3f(.70f,.66f,.58f);
             vaultBlock(stationPier+along*.29,stationPier+along*.40,filletLow,filletHigh,.055);
             glColor3f(.43f,.41f,.38f);
           }
         }
         // v2.279: contrasting narrow stone reveals at the foot and
         // shoulder of each accepted wall pier. Height-clamped to avoid
         // inverted blocks on shorter procedural rooms.
         if(spring-stationBase>.95){
           const double revealBottom=stationBase+.11;
           const double revealTop=spring-.61;
           if(revealTop>revealBottom+.15){
             glColor3f(.66f,.61f,.53f);
             vaultBlock(stationPier-along*.95,stationPier+along*.95,revealBottom,revealBottom+.045,.16);
             glColor3f(.35f,.34f,.33f);
             vaultBlock(stationPier-along*.95,stationPier+along*.95,revealTop-.045,revealTop,.16);
             glColor3f(.43f,.41f,.38f);
           }
         }
         // v2.275: clustered shaft treatment also follows intermediate
         // solid-wall stations; no colonnettes are generated at doorways.
         if(spring-stationBase>.96){
           const double colonetteLow=stationBase+.20;
           const double colonetteHigh=spring-.52;
           if(colonetteHigh>colonetteLow+.12){
             glColor3f(.63f,.59f,.52f);
             for(int side=-1;side<=1;side+=2){
               const sector::V shaft=stationPier+along*(side*.78);
               // Only decorate a successfully submitted shaft; otherwise
               // the capital and pedestal can float beside the wall.
               const bool shaftPlaced=vaultBlock(shaft-along*.19,shaft+along*.19,
                                   colonetteLow,colonetteHigh,.095);
               if(shaftPlaced){
                 vaultBlock(shaft-along*.25,shaft+along*.25,
                            colonetteHigh-.065,colonetteHigh+.015,.12);
                 // Two stepped pedestal courses tie the slender shaft back to
                 // the larger engaged pier, without spanning the doorway.
                 vaultBlock(shaft-along*.28,shaft+along*.28,
                            colonetteLow-.045,colonetteLow+.035,.13);
                 vaultBlock(shaft-along*.34,shaft+along*.34,
                            colonetteLow-.095,colonetteLow-.035,.15);
                 // v2.278: repeat the shaft's articulated masonry courses
                 // at intermediate stations. Limit each collar to the real
                 // shaft height, so short stations never sprout floating trim.
                 // These courses sit on the validated solid-wall pier, not
                 // on a doorway or an unowned neighboring room.
                 const double shaftHeight=colonetteHigh-colonetteLow;
                 for(int course=1;course<=3;++course){
                   const double courseZ=colonetteLow+shaftHeight*(double(course)/4.0);
                   const double collarHalfHeight=std::min(.035,shaftHeight*.045);
                   vaultBlock(shaft-along*.255,shaft+along*.255,
                              courseZ-collarHalfHeight,courseZ+collarHalfHeight,.12);
                 }
                 // Same two load-path ties at the intermediate stations.
                 const sector::V tieMid=(shaft+stationPier)*.5;
                 vaultBlock(tieMid-along*.32,tieMid+along*.32,
                            colonetteLow-.045,colonetteLow+.035,.105);
                 vaultBlock(tieMid-along*.32,tieMid+along*.32,
                            colonetteHigh-.065,colonetteHigh+.015,.105);
               }
             }
             glColor3f(.43f,.41f,.38f);
           }
         }
         // Match the articulated pier courses at intermediate stations.
         // These stations are already checked against the room ownership
         // along their full rib path above.
         if(spring-stationBase>.65){
          const double courseBottom=std::max(stationBase+.12,spring-.84);
          for(int course=0;course<3;++course){
           const double z=courseBottom+course*.20;
           if(z+.045>=spring-.32)break;
           glColor3f(.52f,.49f,.45f);
           vaultBlock(stationPier-along*1.14,stationPier+along*1.14,z,z+.045,.175);
          }
          glColor3f(.68f,.63f,.55f);
          vaultBlock(stationPier-along*1.68,stationPier+along*1.68,spring-.39,spring-.34,.215);
         }
         glColor3f(.43f,.41f,.39f);
         const unsigned stationRibCourses=curvedVaultRib(stationImpost,center,spring,apex,.085);
         ribs+=stationRibCourses;
         if(stationRibCourses!=24){
           ++roomVaultRejectedStations;continue;
         }
         // v2.248: the previous 0.026 bead never passed the 0.04
         // course-width gate. Match the visible wall-rib limestone bead.
         // Match the limestone rib bead at validated intermediate bays.
         glColor3f(.67f,.63f,.55f);
         ribs+=curvedVaultRib(stationImpost,center,spring-.075,apex-.075,.055);
         glColor3f(.43f,.41f,.39f);
         springPoints.push_back(stationImpost);
         ++roomVaultBayStations;
       }
     }
     // v2.133: Roof transition masonry must have a reciprocal physical
     // portal and a shared roof owner. A stale one-way neighbor reference
     // used to create detached lintel bars over unrelated wall sections.
     // v2.134: One physical portal receives one transition, not one from
     // each room. Duplicated coplanar stone bars caused depth fighting.
     for(const auto& edge:vaultRoom.walls){
       if(edge.neighbor<0 || edge.neighbor==static_cast<int>(roomIndex) ||
          static_cast<size_t>(edge.neighbor)>=w.rooms.size())continue;
       if(roomIndex>=static_cast<size_t>(edge.neighbor))continue;
       const auto& adjacent=w.rooms[static_cast<size_t>(edge.neighbor)];
       // v2.178: a vaulted Gothic chamber can connect to an ordinary
       // Gothic chamber. Requiring a vault on BOTH sides suppressed the
       // transition entirely, even though the shared portal was valid.
       // Retain the vault-only rule for non-Gothic neighbors so industrial
       // doorways never inherit cathedral roof masonry.
       const bool adjacentHasVault=roomHasVaultCanopy(adjacent)||roomUsesAdaptiveVault(adjacent);
       const bool adjacentGothic=isGothicMasonryKind(adjacent.kind);
       if(adjacent.outdoor || !(adjacentHasVault||adjacentGothic))continue;
       // v2.137: Guard the full portal span before its coordinates reach
       // masonry submission. A finite squared length alone does not prove
       // that both endpoint coordinates are finite on every platform.
       if(!std::isfinite(edge.a.x)||!std::isfinite(edge.a.y)||
          !std::isfinite(edge.b.x)||!std::isfinite(edge.b.y))continue;
       const double edgeLengthSquared=sector::len2(edge.b-edge.a);
       if(!std::isfinite(edgeLengthSquared) || edgeLengthSquared<2.5*2.5)continue;
       const auto endpointsClose=[](sector::V a,sector::V b){
         return std::isfinite(a.x)&&std::isfinite(a.y)&&
                std::isfinite(b.x)&&std::isfinite(b.y)&&
                sector::len2(a-b)<=.04*.04;
       };
       // Keep the matching edge for height validation, not just a bool.
       ++roomVaultPortalCandidates;
       const auto reciprocalIt=std::find_if(adjacent.walls.begin(),adjacent.walls.end(),
         [&](const auto& other){
           return other.neighbor==static_cast<int>(roomIndex) &&
             ((endpointsClose(edge.a,other.a)&&endpointsClose(edge.b,other.b))||
              (endpointsClose(edge.a,other.b)&&endpointsClose(edge.b,other.a)));
         });
       if(reciprocalIt==adjacent.walls.end()){++roomVaultPortalInvalidPair;continue;}
       // v2.138: A reciprocal portal must be unique. Two matching back
       // references make physical ownership ambiguous and can place a
       // decorative lintel over a duplicated or malformed doorway.
       const auto reciprocalCount=std::count_if(adjacent.walls.begin(),adjacent.walls.end(),
         [&](const auto& other){
           return other.neighbor==static_cast<int>(roomIndex) &&
             ((endpointsClose(edge.a,other.a)&&endpointsClose(edge.b,other.b))||
              (endpointsClose(edge.a,other.b)&&endpointsClose(edge.b,other.a)));
         });
       if(reciprocalCount!=1){++roomVaultPortalInvalidPair;continue;}
       // v2.139: A duplicate portal in the owning room can also create
       // repeated coplanar transition courses even with one return edge.
       const auto ownerCount=std::count_if(vaultRoom.walls.begin(),vaultRoom.walls.end(),
         [&](const auto& other){
           return other.neighbor==edge.neighbor &&
             ((endpointsClose(edge.a,other.a)&&endpointsClose(edge.b,other.b))||
              (endpointsClose(edge.a,other.b)&&endpointsClose(edge.b,other.a)));
         });
       if(ownerCount!=1){++roomVaultPortalInvalidPair;continue;}
       // v2.136: Validate both sides of the aperture before adding any
       // masonry. A non-finite lintel must not silently fall back to the
       // opposite room's height (NaN > 0 is false).
       if(!std::isfinite(edge.lintel)||!std::isfinite(reciprocalIt->lintel)||
          !std::isfinite(vaultRoom.ceil)||!std::isfinite(adjacent.ceil)||
          !std::isfinite(vaultRoom.floor)||!std::isfinite(adjacent.floor))continue;
       // An explicit lintel on only one side is ambiguous: the other side
       // may still be a full-height opening. Never build a floating bar.
       const bool hasLintel=edge.lintel>0;
       if(hasLintel!=(reciprocalIt->lintel>0))continue;
       if(hasLintel && std::abs(edge.lintel-reciprocalIt->lintel)>.04)continue;
       // v2.178: shared roof transitions must be supported by actual
       // vertical room volume on BOTH sides, including Gothic non-vault
       // neighbors. Do not emit a floating crown above a collapsed room.
       if(vaultRoom.ceil<=vaultRoom.floor+.5 || adjacent.ceil<=adjacent.floor+.5){
         ++roomVaultPortalInvalidPair;continue;
       }
       // Both lintelled and full-height portals require a coherent sill.
       // Previously the full-height branch bypassed this validation and
       // could place corner masonry at an invalid or mismatched threshold.
       if(!std::isfinite(edge.sill)||!std::isfinite(reciprocalIt->sill)||
          std::abs(edge.sill-reciprocalIt->sill)>.04){++roomVaultPortalInvalidPair;continue;}
       if(!hasLintel){
         ++roomVaultPortalFullHeight;
         // Full-height Gothic passages cannot carry a lintel or crown.
         // Add only short, roof-level corner voussoirs, leaving the entire
         // central aperture untouched. Both rooms must share sufficient
         // headroom; use the lower ceiling so nothing protrudes above it.
         const double roof=std::min(vaultRoom.ceil,adjacent.ceil);
         const double passageFloor=std::max({vaultRoom.floor,adjacent.floor,edge.sill,reciprocalIt->sill});
         const double span=std::sqrt(edgeLengthSquared);
         // Avoid placing roof accents where one side has a substantially
         // lower ceiling: the stone otherwise floats in the taller room.
         const double ceilingStep=std::abs(vaultRoom.ceil-adjacent.ceil);
         // v2.169: the old fixed 4.2m height / 3.2m width gates
         // excluded otherwise valid Gothic passages. Scale the accent to
         // the actual shared clearance and preserve a generous clear center.
         const double passageHeight=roof-passageFloor;
         if(std::isfinite(roof)&&std::isfinite(passageFloor)&&
            std::isfinite(span)&&ceilingStep<=.55 &&
            passageHeight>=2.8 && span>=2.2){
           const sector::V axis=(edge.b-edge.a)*(1.0/span);
           const double cornerWidth=std::min({.24,span*.045,span*.08});
           const double accentHeight=std::clamp(passageHeight*.095,.20,.38);
           const double high=roof-.12;
           const double low=high-accentHeight;
           // Decorative corner stones occupy less than 5% of either end
           // of the portal span, with no cross-opening horizontal slab.
           glColor3f(.54f,.51f,.46f);
           if(vaultBlock(edge.a,edge.a+axis*cornerWidth,low,high,.045))
             ++roomVaultPortalCornerAccents;
           if(vaultBlock(edge.b-axis*cornerWidth,edge.b,low,high,.045))
             ++roomVaultPortalCornerAccents;
         }
         continue;
       } // full-height portals must remain open
       const double sharedCeiling=std::min(vaultRoom.ceil,adjacent.ceil);
       const double openingTop=std::max(edge.lintel,reciprocalIt->lintel);
       const double sharedFloor=std::max(vaultRoom.floor,adjacent.floor);
       // The two portal sills must also agree. Otherwise a decorative
       // transition can span an opening with incompatible vertical limits.
       // v2.138: An elevated sill or mismatched floor must not leave the
       // portal's apparent open span inverted. Keep every masonry course
       // above a physically valid aperture and below both ceilings.
       const double openingBottom=std::max({sharedFloor,edge.sill,reciprocalIt->sill});
       const double clearance=sharedCeiling-openingTop;
       if(vaultRoom.ceil<=vaultRoom.floor || adjacent.ceil<=adjacent.floor)continue;
       if(!std::isfinite(sharedCeiling)||!std::isfinite(openingTop)||
          !std::isfinite(openingBottom)||
          openingTop<=openingBottom+.5 || clearance<.75){++roomVaultPortalNoSpandrel;continue;}
       // v2.140: Size the portal stonework to the *actual* spandrel.
       // Fixed-height caps formerly consumed nearly the entire space under
       // low roofs and could read as a large solid slab in the doorway.
       // Preserve a measurable roof gap and keep all detail above the lintel.
       const double availableSpandrel=sharedCeiling-openingTop;
       const double inset=std::min(.28,availableSpandrel*.22);
       const double courseHeight=std::min(.14,availableSpandrel*.13);
       const double z=openingTop+inset;
       if(z+courseHeight>sharedCeiling-.12){++roomVaultPortalNoSpandrel;continue;}
       // v2.135: Articulate the portal lintel as a three-course stone
       // assembly, but keep every course strictly ABOVE the doorway.
       // A short upper course and a central keystone make this structural
       // transition legible without creating a full-width opaque slab.
       const double top=std::min(z+courseHeight,sharedCeiling-.12);
       // v2.228: a full-width masonry band across the upper doorway
       // previously appeared as a pale rectangular slab. Use two short
       // springer shoulders and a narrow central keystone instead. All
       // pieces stay strictly above the actual portal lintel.
       const sector::V portalSpan=edge.b-edge.a;
       const bool leftShoulder=vaultBlock(edge.a,edge.a+portalSpan*.19,z,top,.075);
       const bool rightShoulder=vaultBlock(edge.a+portalSpan*.81,edge.b,z,top,.075);
       // The central key must not render if either shoulder was rejected:
       // a free-standing pale stone in the doorway reads as a floating slab.
       // The two supports are evaluated first so the key cannot be orphaned.
       const bool centerKey=leftShoulder&&rightShoulder&&edgeLengthSquared>=4.0 &&
           vaultBlock(edge.a+portalSpan*.475,
                      edge.a+portalSpan*.525,z,top,.075);
       // Do not hang decorative portal crowns from a single surviving
       // shoulder: the result reads as disconnected floating masonry.
       // A complete portal assembly needs both wall-anchored shoulders.
       if(leftShoulder&&rightShoulder){
         ++roomVaultPortalTransitions;
         ribs+=unsigned(leftShoulder)+unsigned(rightShoulder)+unsigned(centerKey);
         const sector::V span=edge.b-edge.a;
         const double spanLength=std::sqrt(edgeLengthSquared);
         // Embed the raised shoulder course in its support. A positive
         // offset here left a visible air gap through every portal capital.
         const double capLow=top-cathedral::supportOverlap;
         const double capHigh=std::min(capLow+std::min(.105,availableSpandrel*.09),sharedCeiling-.075);
         if(spanLength>=3.2 && capHigh>capLow+.025 &&
            sharedCeiling-capHigh>=.045){
           // Raised shoulder stones leave the center exposed for a
           // distinct, recessed keystone rather than a solid overlay.
           // v2.229: upper caps formerly covered 78% of the portal width
           // despite v2.228 removing the full-width lower band. Keep
           // the second course above the shoulder footprint instead.
           const sector::V leftEnd=edge.a+span*.19;
           const sector::V rightStart=edge.a+span*.81;
           const bool upperLeft=vaultBlock(edge.a,leftEnd,capLow,capHigh,.075);
           const bool upperRight=vaultBlock(rightStart,edge.b,capLow,capHigh,.075);
           ribs+=unsigned(upperLeft)+unsigned(upperRight);
           const double keyLow=top-cathedral::supportOverlap;
           const double keyHigh=std::min(top+std::min(.205,availableSpandrel*.18),sharedCeiling-.075);
           if(keyHigh>keyLow+.025 && upperLeft && upperRight)
             vaultBlock(edge.a+span*.46,edge.a+span*.54,
                        keyLow,keyHigh,.125);
           // v2.141: Recessed upper tracery between the shoulder caps.
           // Restrict it to the solid spandrel, away from the open doorway,
           // and give the tracery a smaller projection than the keystone.
           const double traceryLow=capHigh+std::min(.035,availableSpandrel*.025);
           const double traceryHigh=std::min(traceryLow+std::min(.14,availableSpandrel*.09),sharedCeiling-.10);
           bool traceryPlaced=false;
           if(upperLeft && upperRight && spanLength>=4.5 &&
              traceryHigh>traceryLow+.035){
             const bool leftTracery=vaultBlock(edge.a+span*.27,edge.a+span*.34,
                                               traceryLow,traceryHigh,.055);
             const bool rightTracery=vaultBlock(edge.a+span*.66,edge.a+span*.73,
                                                traceryLow,traceryHigh,.055);
             traceryPlaced=leftTracery&&rightTracery;
             if(leftTracery&&rightTracery)++roomVaultPortalTraceryPairs;
           }
           // v2.230: previous crown used eight broad horizontal blocks,
           // each spanning a large fraction of the doorway. They read as
           // detached pale slabs in perspective. Build narrow, discrete
           // stepped voussoirs instead, never a continuous lintel band.
           // Only reserve space for tracery that actually rendered. An
           // unplaced tracery height could incorrectly suppress the crown.
           // Attach the lowest voussoirs directly to their shoulder caps.
           // An upward offset created an unsupported air gap at both feet.
           // When tracery is present, it is decorative rather than a bearing
           // surface; it must not lift the arch away from the stone supports.
           const double archBase=capHigh-.025;
           // Each voussoir overlaps its neighbour in plan and elevation.
           // The old .018-wide blocks were isolated floating chips rather
           // than a load-bearing pointed arch silhouette.
           const double archRise=std::min(.25,availableSpandrel*.16);
           const double archThickness=std::min(.105,availableSpandrel*.085);
           if(upperLeft && upperRight && spanLength>=5.2 &&
              archThickness>=.04 &&
              archBase+archRise+archThickness<sharedCeiling-.085){
             unsigned crownCourses=0;
             for(int side=0;side<2;++side){
               for(int step=0;step<4;++step){
                 // Start at the shoulder elevation, not one half-step up.
                 const double u=step/4.;
                 // Start inside the shoulder and terminate near the
                 // centreline. Adjacent voussoirs overlap by 0.03 span.
                 const double centerU=side==0 ? .19+step*.075 : .81-step*.075;
                 const double halfWidth=.0525;
                 const double low=archBase+archRise*u;
                 const double high=low+archThickness;
                 if(vaultBlock(edge.a+span*(centerU-halfWidth),
                               edge.a+span*(centerU+halfWidth),
                               low,high,.062))++crownCourses;
               }
             }
             // Close the gap between the two inward-running arch arms.
             // Their last blocks end at .4675 and start at .5325 of the
             // portal width; without a narrow central key the silhouette
             // remains visibly split even when all eight stones succeed.
             // Keep the key as short masonry, not a full-width lintel.
             if(crownCourses==8){
               const double keyLow=archBase+archRise*.75;
               const double keyHigh=keyLow+archThickness;
               const bool crownKey=keyHigh<sharedCeiling-.085 &&
                   vaultBlock(edge.a+span*.455,
                              edge.a+span*.545,
                              keyLow,keyHigh,.062);
               if(crownKey)++roomVaultPointedCrowns;
             }
           }
         }
       }
     }
     // v2.59.292: bay stations are collected wall-by-wall, which is NOT a
     // geometric perimeter ordering when room edges are reversed or a long
     // wall contains several stations. Sorting by bearing prevents crossed
     // ceiling chords and the fragmented, detached lattice they produce.
     // A stable tie-breaker makes the result deterministic across runs.
     std::sort(springPoints.begin(),springPoints.end(),[&](const sector::V& a,const sector::V& b){
       const double aa=std::atan2(a.y-center.y,a.x-center.x);
       const double ab=std::atan2(b.y-center.y,b.x-center.x);
       if(aa!=ab)return aa<ab;
       const double da=sector::len2(a-center),db=sector::len2(b-center);
       if(da!=db)return da<db;
       return a.x!=b.x?a.x<b.x:a.y<b.y;
     });
     // Discard near-identical springs: otherwise short zero-length perimeter
     // links can create bright overlapping caps at one wall station.
     springPoints.erase(std::unique(springPoints.begin(),springPoints.end(),[](const sector::V& a,const sector::V& b){
       return sector::len2(a-b)<.08*.08;
     }),springPoints.end());
     // v2.240: angular sorting has a circular seam at -pi/+pi. The first
     // and last springs can be the same wall station even after adjacent
     // deduplication. Remove this wraparound duplicate before connecting
     // the final bay; otherwise it creates a zero-length seam arch.
     if(springPoints.size()>1 &&
        sector::len2(springPoints.front()-springPoints.back())<.08*.08){
       springPoints.pop_back();
     }
     // Collapse repeated spring anchors before building a perimeter. This
     // prevents zero-length links and doubled spans in subdivided wall bays.
     // Preserve insertion order so the polygon's original adjacency remains.
     std::vector<sector::V> uniqueSpringPoints;
     uniqueSpringPoints.reserve(springPoints.size());
     for(const auto& anchor:springPoints){
       const bool repeated=std::any_of(uniqueSpringPoints.begin(),uniqueSpringPoints.end(),
         [&](const sector::V& prior){return sector::len2(anchor-prior)<.08*.08;});
       if(!repeated)uniqueSpringPoints.push_back(anchor);
     }
     springPoints.swap(uniqueSpringPoints);
     // v2.59.288: connect neighboring wall springings with actual transverse
     // pointed arches. Unlike a center-only star, these form a readable
     // continuous bay perimeter. Test the entire span against room ownership
     // so a concave room or portal cannot acquire an accidental cross-room rib.
     unsigned localPerimeterLinks=0;
     std::vector<sector::V> validPerimeterMidpoints;
     // A concave or subdivided bay can repeat an undirected span even after
     // anchor deduplication. Draw each transverse rib at most once.
     std::vector<std::pair<sector::V,sector::V>> emittedPerimeterSpans;
     if(springPoints.size()>=2){
       // A two-anchor bay has one span, not a closed polygon. Traversing
       // both directions drew two identical Gothic arches on top of each
       // other, creating z-fighting, excessive brightness and false links.
       // For three or more anchors the closed perimeter remains intentional.
       const size_t perimeterSpanCount=springPoints.size()==2 ? 1 : springPoints.size();
       for(size_t i=0;i<perimeterSpanCount;++i){
         const sector::V a=springPoints[i],b=springPoints[(i+1)%springPoints.size()];
         const bool duplicateSpan=std::any_of(emittedPerimeterSpans.begin(),emittedPerimeterSpans.end(),
           [&](const auto& prior){
             return (sector::len2(prior.first-a)<.08*.08 && sector::len2(prior.second-b)<.08*.08) ||
                    (sector::len2(prior.first-b)<.08*.08 && sector::len2(prior.second-a)<.08*.08);
           });
         if(duplicateSpan){++roomVaultSkippedSpans;continue;}
         const double span=std::sqrt(sector::len2(b-a));
         if(span<2.0 || span>15.0){++roomVaultSkippedSpans;continue;}
         // v2.143: sample the *whole* candidate rib at a bounded world-space
         // interval. Seven fixed probes could miss narrow concave recesses
         // and allow a rib to cross a neighboring room or open courtyard.
         // Include near-endpoint samples; spring anchors themselves sit on
         // boundary walls and cannot reliably be classified as interior.
         const int ownershipSamples=std::clamp(
             static_cast<int>(std::ceil(span/.45)),8,48);
         bool inside=true;
         for(int sample=1;sample<ownershipSamples;++sample){
           const sector::V q=a+(b-a)*(double(sample)/double(ownershipSamples));
           if(sector::locate(w,q)!=static_cast<int>(roomIndex)){inside=false;break;}
         }
         // v2.241: the centerline alone does not prove that a thick rib
         // belongs to this room. Check both sides of its footprint away
         // from boundary-mounted spring points. This rejects ribs that
         // skim across narrow neighboring rooms or doorway recesses.
         if(inside){
           const sector::V normal=sector::V{-(b.y-a.y)/span,(b.x-a.x)/span};
           constexpr double ribFootprint=.105;
           for(int sample=2;sample<ownershipSamples-1 && inside;++sample){
             const double t=double(sample)/double(ownershipSamples);
             if(t<.15 || t>.85)continue;
             const sector::V q=a+(b-a)*t;
             if(sector::locate(w,q+normal*ribFootprint)!=static_cast<int>(roomIndex) ||
                sector::locate(w,q-normal*ribFootprint)!=static_cast<int>(roomIndex))
               inside=false;
           }
         }
         if(!inside){++roomVaultSkippedSpans;continue;}
         // Two symmetric rising halves produce a pointed high arch rather
         // than a low horizontal tie or a large opaque ceiling slab.
         const sector::V middle=(a+b)*.5;
         // v2.266: the previous fixed 0.72-unit rise flattened every long
         // transverse arch into a shallow tie regardless of its width.
         // Give wider cathedral bays a taller pointed silhouette, while
         // retaining roof clearance and the established narrow-bay rise.
         const double availableRise=apex-spring-.12;
         const double proportionalRise=std::clamp(span*.16,.72,1.65);
         const double ridge=spring+std::min(availableRise,proportionalRise);
         if(!std::isfinite(ridge) || !std::isfinite(availableRise) ||
            availableRise<=.16 || ridge<=spring+.16 ||
            ridge+.015>=apex){++roomVaultSkippedSpans;continue;}
         // Do not reserve a span until both curved arms are actually complete.
         // A rejected arm must not prevent a later valid candidate from
         // occupying the same undirected span.
         // Validate both arms together before emitting either: one rejected
         // side must not leave the other as a disconnected floating half-arch.
         if(!completeCurvedRib(a,middle,spring,ridge,.075) ||
            !completeCurvedRib(b,middle,spring,ridge,.075)){
           ++roomVaultSkippedSpans;continue;
         }
         const unsigned leftRib=curvedVaultRib(a,middle,spring,ridge,.075);
         const unsigned rightRib=curvedVaultRib(b,middle,spring,ridge,.075);
         const unsigned added=leftRib+rightRib;
         roomVaultCrossRibs+=added;
         if(leftRib==24 && rightRib==24)ribs+=added;
         // A half-arch is not a connected transverse bay: do not let a
         // single successful arm qualify the span as a boss support.
         // Each curved half consists of exactly 24 validated stone courses.
         // Partial output is not a load-bearing connection for a ceiling boss.
         const bool connectedArch=leftRib==24 && rightRib==24;
         if(connectedArch){
           // v2.263: a completed transverse arch needs a visible crown
           // connection at its ridge. The curved halves terminate at the
           // midpoint, but their segmented end faces can leave a narrow
           // notch. Fit a compact keystone to the actual local span,
           // never a full-width horizontal portal lintel.
           const sector::V archAxis=(b-a)*(1.0/span);
           const double keyHalfLength=std::min(.115,span*.035);
           const double keyBottom=ridge-.095;
           const double keyTop=std::min(ridge+.035,apex-.045);
           if(keyTop>keyBottom+.045){
             glColor3f(.62f,.59f,.53f);
             if(vaultBlock(middle-archAxis*keyHalfLength,
                           middle+archAxis*keyHalfLength,
                           keyBottom,keyTop,.085))++ribs;
             glColor3f(.43f,.41f,.38f);
           }
           emittedPerimeterSpans.emplace_back(a,b);
           ++roomVaultPerimeterLinks;
           ++localPerimeterLinks;
           // One ceiling boss support per distinct arch junction.
           const bool distinct=std::none_of(validPerimeterMidpoints.begin(),validPerimeterMidpoints.end(),
             [&](const sector::V& existing){return sector::len2(existing-middle)<.08*.08;});
           if(distinct)validPerimeterMidpoints.push_back(middle);
         }
         // v2.116: carved limestone bead beneath each validated transverse
         // arch. Both halves inherit the same fully-contained bay span.
         if(connectedArch){
           glColor3f(.65f,.61f,.53f);
           // Beads are decorative: both halves must be valid for a complete
           // molding, and only then may they count toward the bay detail.
           // .023 was always rejected by slopedVaultCourse (minimum .04),
           // so the advertised limestone molding never actually rendered.
           // Use a slim but valid .05 half-width and preflight both sides.
           if(completeCurvedRib(a,middle,spring-.065,ridge-.065,.05) &&
              completeCurvedRib(b,middle,spring-.065,ridge-.065,.05)){
             const unsigned beadLeft=curvedVaultRib(a,middle,spring-.065,ridge-.065,.05);
             const unsigned beadRight=curvedVaultRib(b,middle,spring-.065,ridge-.065,.05);
             if(beadLeft==24 && beadRight==24)ribs+=beadLeft+beadRight;
           }
           glColor3f(.43f,.41f,.38f);
           // v2.260: complete transverse arches also need the recessed
           // shadow course already used by the center-to-boss tie ribs.
           // Preflight both halves before drawing either so the new
           // molding never produces a dangling one-sided arch detail.
           const double shadowSpring=spring-.105;
           const double shadowRidge=ridge-.105;
           if(completeCurvedRib(a,middle,shadowSpring,shadowRidge,.052) &&
              completeCurvedRib(b,middle,shadowSpring,shadowRidge,.052)){
             glColor3f(.29f,.28f,.27f);
             const unsigned shadowLeft=curvedVaultRib(a,middle,shadowSpring,shadowRidge,.052);
             const unsigned shadowRight=curvedVaultRib(b,middle,shadowSpring,shadowRidge,.052);
             if(shadowLeft==24 && shadowRight==24)ribs+=shadowLeft+shadowRight;
             glColor3f(.43f,.41f,.38f);
           }
           // v2.265: the compact apex keystone is already emitted at the
           // beginning of connectedArch. Do not submit a second overlapping
           // cap here: coplanar stone faces can flicker (z-fighting) and
           // create a pale slab where the two arch arms meet.

         }
       }
     }
     // v2.144: a boss is only valid when the entire ornament footprint
     // belongs to this room. A centroid in a concave room may lie outdoors;
     // the old unconditional boss could float across an open courtyard.
     // Also require a *connected* perimeter arch, not merely an unrelated
     // decorative rib elsewhere in the room.
     bool bossOwned=sector::locate(w,center)==static_cast<int>(roomIndex);
     constexpr double bossFootprint=.34;
     constexpr double bossPi=3.14159265358979323846;
     // Check both the rim and inner ring: a concave boundary can cut
     // through the ornament without touching its sixteen outer probes.
     for(int ring=1;ring<=2 && bossOwned;++ring){
       const double radius=bossFootprint*(double(ring)/2.0);
       for(int probe=0;probe<24 && bossOwned;++probe){
         const double angle=probe*(2.0*bossPi/24.0);
         const sector::V q=center+sector::V{std::cos(angle),std::sin(angle)}*radius;
         if(sector::locate(w,q)!=static_cast<int>(roomIndex))bossOwned=false;
       }
     }
     // v2.145: a central boss needs a *structural bay*, not just one
     // isolated transverse rib. Require two perimeter connections and
     // enough vertical depth for the lowest carved crown course.
     // v2.146: a perimeter arch elsewhere in a concave room does not
     // actually support a boss at the centroid. Trace a bounded interior
     // corridor from the boss to each valid transverse arch midpoint.
     // Require two independently reachable supports before drawing the boss.
     unsigned reachableBossSupports=0;
     std::vector<sector::V> reachableSupportDirections;
     std::vector<sector::V> bossSupportMidpoints;
     if(bossOwned){
       for(const sector::V& midpoint:validPerimeterMidpoints){
         const double reach=std::sqrt(sector::len2(midpoint-center));
         if(!std::isfinite(reach) || reach<.4 || reach>15.0)continue;
         const int samples=std::clamp(static_cast<int>(std::ceil(reach/.35)),4,64);
         bool clear=true;
         // A centreline can pass through a narrow doorway while the
         // limestone boss-support rib clips the adjacent room or wall.
         // Check a finite-width corridor on both sides, as for the bay ribs.
         const sector::V direction=(midpoint-center)*(1.0/reach);
         const sector::V normal{-direction.y,direction.x};
         constexpr double supportHalfWidth=.105;
         // Validate the entire interior support footprint, including its
         // two ends. A narrow slit at the boss or arch midpoint must not
         // masquerade as a sound rib connection.
         for(int k=0;k<=samples;++k){
           const sector::V q=center+(midpoint-center)*(double(k)/double(samples));
           if(sector::locate(w,q)!=static_cast<int>(roomIndex) ||
              sector::locate(w,q+normal*supportHalfWidth)!=static_cast<int>(roomIndex) ||
              sector::locate(w,q-normal*supportHalfWidth)!=static_cast<int>(roomIndex)){
             clear=false;break;
           }
         }
         // Two nearly collinear links to the same side do not support a
         // suspended centre boss as a two-direction Gothic vault junction.
         if(clear){
           const bool independent=std::none_of(reachableSupportDirections.begin(),
             reachableSupportDirections.end(),[&](const sector::V& prior){
               return prior.x*direction.x+prior.y*direction.y>.94;
             });
           if(independent){
             reachableSupportDirections.push_back(direction);
             bossSupportMidpoints.push_back(midpoint);
             ++reachableBossSupports;
           }
         }
       }
     }
     // A reachable perimeter link is not a visible structural rib. Preflight
     // two actual center-to-arch stone runs before enabling the central boss;
     // otherwise the ornament could appear suspended in empty ceiling space.
     // Prefer two geometrically separated, renderable ribs. The previous
     // first-two selection could suppress a valid boss when an early link
     // failed preflight even though later supports were available.
     // Preflight each reachable structural tie exactly once. The previous
     // nested pair search recalculated the same 24-segment rib repeatedly,
     // making large cathedral bays disproportionately expensive.
     std::vector<bool> validBossTies(bossSupportMidpoints.size(),false);
     if(bossOwned){
       for(size_t i=0;i<bossSupportMidpoints.size();++i){
         const sector::V direction=bossSupportMidpoints[i]-center;
         const double length=std::sqrt(sector::len2(direction));
         validBossTies[i]=std::isfinite(length) && length>=.001 &&
             completeCurvedRib(bossSupportMidpoints[i],center,
                               spring+.10,apex-.10,.075);
       }
     }
     bool bossTieRibsValid=false;
     size_t bossTieFirst=0,bossTieSecond=0;
     double bestTieSeparation=-2.0;
     for(size_t first=0;bossOwned && first<bossSupportMidpoints.size();++first){
       const sector::V a=bossSupportMidpoints[first]-center;
       const double aLength=std::sqrt(a.x*a.x+a.y*a.y);
       if(!validBossTies[first] || aLength<.001)continue;
       for(size_t second=first+1;second<bossSupportMidpoints.size();++second){
         const sector::V b=bossSupportMidpoints[second]-center;
         const double bLength=std::sqrt(b.x*b.x+b.y*b.y);
         if(!validBossTies[second] || bLength<.001)continue;
         const double separation=1.0-(a.x*b.x+a.y*b.y)/(aLength*bLength);
         if(separation>bestTieSeparation){
           bestTieSeparation=separation;
           bossTieFirst=first;
           bossTieSecond=second;
           bossTieRibsValid=true;
         }
       }
     }
     const bool bossSupported=localPerimeterLinks>=2 &&
         bossTieRibsValid && reachableBossSupports>=2 &&
         std::isfinite(apex) && std::isfinite(spring) &&
         apex-spring>.65 && apex-.285>spring+.05;
     if(!(bossOwned && bossSupported)){
       ++roomVaultRejectedBosses;
       // v2.159: This counts candidates REJECTED for insufficient support,
       // not disconnected bosses that were actually drawn. The geometry
       // below is only emitted when bossSupported is true.
       if(bossOwned && reachableBossSupports<2)++roomVaultDisconnectedBosses;
     }
     // Crossed diagonal ribs tie validated perimeter arches into a boss.
     const sector::V east{.27,0},north{0,.27};
     if(bossOwned && bossSupported){
       // Render the validated structural ties, connecting the arch junctions
       // to the central boss rather than leaving only a tiny central cross.
       // The two primary ties carry the boss. When the room has further
       // independently reachable vault supports, draw up to two secondary
       // ties to form a four-way Gothic rib junction instead of a bare cross.
       // Preflight each extra rib and require angular separation from the
       // selected supports to avoid overlapping stonework.
       std::vector<size_t> drawnTies{bossTieFirst,bossTieSecond};
       for(size_t candidate=0;candidate<bossSupportMidpoints.size() && drawnTies.size()<4;++candidate){
         if(candidate==bossTieFirst || candidate==bossTieSecond)continue;
         const sector::V direction=bossSupportMidpoints[candidate]-center;
         const double length=std::sqrt(direction.x*direction.x+direction.y*direction.y);
         if(length<.001 || !std::isfinite(length))continue;
         bool distinct=true;
         for(const size_t prior:drawnTies){
           const sector::V previous=bossSupportMidpoints[prior]-center;
           const double priorLength=std::sqrt(previous.x*previous.x+previous.y*previous.y);
           if(priorLength<.001){distinct=false;break;}
           const double cosine=(direction.x*previous.x+direction.y*previous.y)/(length*priorLength);
           if(cosine>.90){distinct=false;break;}
         }
         if(distinct && validBossTies[candidate])drawnTies.push_back(candidate);
       }
       unsigned completedTieRuns=0;
       for(const size_t tie:drawnTies){
         const unsigned tieCourses=curvedVaultRib(bossSupportMidpoints[tie],center,
                                                 spring+.10,apex-.10,.075);
         ribs+=tieCourses;
         if(tieCourses==24){
           ++completedTieRuns;
           // v2.258: expose a slim carved limestone bead under each
           // completed center-to-perimeter tie. Unlike the earlier
           // structural-only ribs this creates a visible material edge
           // across the bay. Keep it below the structural course and
           // preflight the entire 24-course run before drawing anything.
           // The width must exceed slopedVaultCourse's .04 minimum.
           const sector::V from=bossSupportMidpoints[tie];
           if(completeCurvedRib(from,center,spring+.035,apex-.165,.05)){
             glColor3f(.66f,.61f,.52f);
             const unsigned beadCourses=curvedVaultRib(from,center,
                                                       spring+.035,apex-.165,.05);
             if(beadCourses==24)ribs+=beadCourses;
             glColor3f(.43f,.41f,.38f);
           }
           // A second, lower inset course gives each completed tie a
           // readable two-tier Gothic profile instead of a flat stripe.
           // Validate the whole run before drawing to avoid broken trim.
           // Both .052 and .05 exceed the sloped-course width threshold.
           if(completeCurvedRib(from,center,spring+.012,apex-.205,.052)){
             glColor3f(.29f,.28f,.27f);
             const unsigned shadowCourses=curvedVaultRib(from,center,
                                                         spring+.012,apex-.205,.052);
             if(shadowCourses==24)ribs+=shadowCourses;
             glColor3f(.43f,.41f,.38f);
           }
         }
       }
       // Only emit the carved boss if two load-bearing rib runs were
       // actually submitted.  Preflight success alone is insufficient.
       if(completedTieRuns>=2){
         unsigned bossPieces=0;
       if(vaultBlock(center-east,center+east,apex-.16,apex-.015,.13)){++ribs;++bossPieces;}
       if(vaultBlock(center-north,center+north,apex-.16,apex-.015,.13)){++ribs;++bossPieces;}
       // Two nested carved keystone tiers, well above the doorway band.
       const sector::V bossX{.19,0},bossY{0,.19};
       if(vaultBlock(center-bossX,center+bossX,apex-.24,apex-.17,.17)){++ribs;++bossPieces;}
       if(vaultBlock(center-bossY,center+bossY,apex-.24,apex-.17,.17)){++ribs;++bossPieces;}
       // v2.116: an eight-petal carved crown sits directly beneath the
       // existing central boss. Its compact footprint remains inside the
       // verified room center and below the roof depth plane.
       glColor3f(.70f,.65f,.56f);
       constexpr double crownPi=3.14159265358979323846;
       for(int petal=0;petal<8;++petal){
         const double angle=(petal+.5)*(2.0*crownPi/8.0);
         const sector::V direction{std::cos(angle),std::sin(angle)};
         const sector::V from=center+direction*.10;
         const sector::V to=center+direction*.29;
         if(vaultBlock(from,to,apex-.285,apex-.245,.055)){++ribs;++bossPieces;}
       }
       glColor3f(.43f,.41f,.38f);
       if(bossPieces>0)++roomVaultOwnedBosses;
       else ++roomVaultRejectedBosses;
       } else {
         ++roomVaultRejectedBosses;
       }
     }
     if(ribs>2){++roomVaults;roomVaultRibs+=ribs;}
   }
   if(vaultBatchOpen)countedEnd();
   if(vaultTextured)glEnable(GL_TEXTURE_2D);
 }
 static bool placementReportEmitted=false;
 if(!placementReportEmitted){
   placementReportEmitted=true;
   std::fprintf(stderr,"ARCHITECTURE_DECORATION_PLACEMENT: eligible=%u accepted=%u wall_rejected=%u doorway_rejected=%u neighbor_rejected=%u distant_skipped=%u\n",placementStats.eligible,placementStats.accepted,placementStats.wall,placementStats.doorway,placementStats.neighbor,placementStats.distant);
   std::fprintf(stderr,"ARCHITECTURE_ROOM_VAULTS: mode=%s rooms=%u ribs=%u piers=%u cross_rib_segments=%u skipped_spans=%u bay_stations=%u portal_transitions=%u portal_tracery_pairs=%u pointed_portal_crowns=%u rejected_stations=%u eligible_walls=%u rejected_midpoint_rays=%u low_headroom=%u cleared_roof_rooms=%u perimeter_links=%u owned_bosses=%u rejected_bosses=%u rejected_disconnected_boss_candidates=%u portal_candidates=%u portal_full_height=%u portal_invalid_pairs=%u portal_no_spandrel=%u portal_corner_accents=%u\n",hideAssemblyMeshes?"hidden":"normal",roomVaults,roomVaultRibs,roomVaultPiers,roomVaultCrossRibs,roomVaultSkippedSpans,roomVaultBayStations,roomVaultPortalTransitions,roomVaultPortalTraceryPairs,roomVaultPointedCrowns,roomVaultRejectedStations,roomVaultEligibleWalls,roomVaultRejectedRays,roomVaultLowHeadroom,roomVaultCeilingClearance,roomVaultPerimeterLinks,roomVaultOwnedBosses,roomVaultRejectedBosses,roomVaultDisconnectedBosses,roomVaultPortalCandidates,roomVaultPortalFullHeight,roomVaultPortalInvalidPair,roomVaultPortalNoSpandrel,roomVaultPortalCornerAccents);
   std::fprintf(stderr,"ARCHITECTURE_ASSEMBLY_VISIBILITY: mode=%s accepted=%u drawn=%u\n",hideAssemblyMeshes?"hidden":"normal",assemblyStats.accepted,drawnAssemblies);
   std::fprintf(stderr,"ARCHITECTURE_ASSEMBLY_PLACEMENT: candidates=%u accepted=%u wall_rejected=%u doorway_rejected=%u neighbor_rejected=%u no_anchor=%u center_rejected=%u roof_rejected=%u mesh_blocks=%u support_blocks=%u crown_blocks=%u\n",assemblyStats.candidates,assemblyStats.accepted,assemblyStats.wallRejected,assemblyStats.doorwayRejected,assemblyStats.neighborRejected,assemblyStats.noAnchor,assemblyStats.centerRejected,assemblyStats.roofRejected,assemblyStats.meshBlocks,assemblyStats.supportBlocks,assemblyStats.crownBlocks);
 }
 glDisable(GL_FOG);
 // Draw closed door panels at actual portal locations.
for(const auto& door:game.doors){
 PrimitivePassScope doorPass("door_leaf");
 ArchitecturalCounterScope doorCounterScope;
 const auto& room=w.rooms[door.room];const auto& wall=room.walls[door.wall];
 const auto& other=w.rooms[door.otherRoom];
 const double low=std::max({room.floorAt(wall.a),room.floorAt(wall.b),other.floorAt(wall.a),other.floorAt(wall.b),wall.sill});
 const double ceiling=std::min({room.ceil,other.ceil,wall.lintel>0?wall.lintel:1e6});
 const double top=std::min(ceiling,low+2.4);
 if(top<=low+1e-5)continue;
 // Cathedral doors retain sliding and collision, but use restrained stone/metal.
 const bool gothicDoor=cathedral::doorMasonry(w,game.doors,door,cathedralViewWallContinuity);
 // Two sliding leaves retract laterally. They never shrink, stretch, or
 // reveal a gap ABOVE the door. Geometry and decorations use the same transform.
 // At openness >= .92 the gameplay collision permits passage.
 const double openness=std::clamp(door.openness,0.0,1.0);
 const double dx=wall.b.x-wall.a.x,dy=wall.b.y-wall.a.y,dist=std::hypot(dx,dy);
 if(dist<=.01)continue;
 const double nx=-dy/dist*.035,ny=dx/dist*.035;
 auto leaf=[&](double t0,double t1,bool left){
  const double slide=(left?-1.:1.)*openness*.51;
  const double l=std::max(0.0,t0+slide),h=std::min(1.0,t1+slide);
  if(h<=l+1e-5)return;
  // Avoid coplanar depth flicker with wall faces and preserve alpha-independent panels.
  const GLboolean wasCulling=glIsEnabled(GL_CULL_FACE);glDisable(GL_CULL_FACE);
  const GLboolean wasAlpha=glIsEnabled(GL_ALPHA_TEST),wasTextured=glIsEnabled(GL_TEXTURE_2D);
  glDisable(GL_ALPHA_TEST);glDisable(GL_TEXTURE_2D);
  // Both faces carry the same leaf-local design. Clip against the jamb,
  // never rescale the design into the remaining width as the door opens.
  const double height=top-low;
  auditedBegin(GL_QUADS);
  for(int face : {-1,1}){
   auto panel=[&](double u0,double u1,double z0,double z1,double layer,
                  float red,float green,float blue){
    const double a=std::max(l,t0+slide+.5*u0);
    const double b=std::min(h,t0+slide+.5*u1);
    if(b<=a+1e-6)return;
    const double offset=face*(1.+layer);
    auto point=[&](double t,double z){
     countedVertex3d(wall.a.x+dx*t+nx*offset,low+height*z,-(wall.a.y+dy*t+ny*offset));
    };
    glColor3f(red,green,blue);
    point(a,z0);point(b,z0);point(b,z1);point(a,z1);
   };
   panel(0,1,0,1,0,.105f,.115f,.14f);
   const float warmth=gothicDoor?.09f:0.f;
   for(int k=0;k<6;++k){
    const double u=.06+.88*k/6.;
    const float value=.225f+.018f*((k*5+(left?0:1))%4);
    panel(u,u+.14,.04,.96,.14,value+warmth,value+.025f,value+.075f-warmth);
    panel(u,u+.009,.04,.96,.25,.46f,.43f,.39f);
   }
   for(double u : {.018,.926}){
    panel(u,u+.056,.014,.986,.34,.43f+warmth,.40f,.35f);
    panel(u,u+.012,.014,.986,.47,.68f,.61f,.48f);
   }
   for(double z : {.055,.255,.695,.895}){
    panel(.01,.99,z,z+.05,.58,.15f,.17f,.20f);
    panel(.01,.99,z+.04,z+.05,.70,.50f+warmth,.46f,.38f);
    for(double u : {.09,.465,.84})
     panel(u,u+.055,z+.009,z+.031,.8,.69f,.57f,.37f);
   }
   // Stepped escutcheon beside the moving centre seam.
   const double center=left?.80:.20;
   panel(center-.145,center+.145,.405,.595,.61,.12f,.135f,.16f);
   panel(center-.10,center+.10,.429,.571,.76,.55f,.46f,.32f);
   const float r=door.locked?.98f:.12f,g=door.locked?.42f:.76f,b=door.locked?.09f:.99f;
   panel(center-.060,center+.060,.457,.543,.92,r,g,b);
   panel(left?.965:.015,left?.985:.035,.36,.64,.98,r,g,b);
  }
  auditedEnd();
  if(wasTextured)glEnable(GL_TEXTURE_2D);
  if(wasAlpha)glEnable(GL_ALPHA_TEST);
  if(wasCulling)glEnable(GL_CULL_FACE);
 };
 leaf(0,.5,true);leaf(.5,1,false);
}

// Goal beacon at the generated level endpoint.
{int goalRoom=sector::locate(w,w.goal);double base=goalRoom>=0?w.rooms[goalRoom].floorAt(w.goal):0;glColor3f(game.completed?.2f:1.f,1.f,.3f);billboard(w.goal,base+.1,1.3,.7,angle,art.health);}
glDisable(GL_ALPHA_TEST);glDisable(GL_TEXTURE_2D);
// Simple reticle rendered in screen space.
glDisable(GL_FOG);glDisable(GL_DEPTH_TEST);glDisable(GL_STENCIL_TEST);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,width,height,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();glColor3f(.9f,.9f,.65f);auditedBegin(GL_LINES);glVertex2i(width/2-7,height/2);glVertex2i(width/2+7,height/2);glVertex2i(width/2,height/2-7);glVertex2i(width/2,height/2+7);auditedEnd();
// Animated weapon silhouette and muzzle flash in the first-person HUD.
glEnable(GL_TEXTURE_2D);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glBindTexture(GL_TEXTURE_2D,game.weapon==1?art.weapon2:art.weapon);glColor4f(1,1,1,1);
double sway=std::sin(animation*8)*3, recoil=game.recoil*55+flash*15+game.reloadTimer*35;double x=width*.5+sway,y=height+recoil; if(game.weapon==1){glColor4f(.65f,.9f,1,1);}
auditedBegin(GL_QUADS);glTexCoord2d(0,0);glVertex2d(x-110,y-235);glTexCoord2d(1,0);glVertex2d(x+110,y-235);glTexCoord2d(1,1);glVertex2d(x+110,y+30);glTexCoord2d(0,1);glVertex2d(x-110,y+30);auditedEnd();glDisable(GL_TEXTURE_2D);
if(flash>0||game.muzzleFlash>0){glColor4f(1,.8f,.2f,float(std::min(1.,flash*8)));auditedBegin(GL_TRIANGLES);glVertex2d(x-15,y-210);glVertex2d(x+15,y-210);glVertex2d(x,y-310);auditedEnd();}
if(game.damageFlash>0||game.impactFlash>0){glEnable(GL_BLEND);glColor4f(game.damageFlash>0?1.f:1.f,game.damageFlash>0?.08f:.8f,.04f,float(std::min(.32,std::max(game.damageFlash,game.impactFlash))));auditedBegin(GL_QUADS);glVertex2i(0,0);glVertex2i(width,0);glVertex2i(width,height);glVertex2i(0,height);auditedEnd();glDisable(GL_BLEND);}
// Door, goal, and completion markers are visible in-world and on the HUD.
// Minimal 2D status bars for health and ammunition.
if(game.completed){glColor3f(.1f,.9f,.3f);auditedBegin(GL_QUADS);glVertex2i(width/2-160,35);glVertex2i(width/2+160,35);glVertex2i(width/2+160,55);glVertex2i(width/2-160,55);auditedEnd();}
auditedBegin(GL_QUADS);glColor3f(.7f,.14f,.12f);glVertex2i(20,height-30);glVertex2i(20+game.health*2,height-30);glVertex2i(20+game.health*2,height-20);glVertex2i(20,height-20);
glColor3f(.85f,.72f,.15f);glVertex2i(20,height-15);glVertex2i(20+std::min(game.ammo,100)*2,height-15);glVertex2i(20+std::min(game.ammo,100)*2,height-5);glVertex2i(20,height-5);auditedEnd();}

// Self-contained 5x7 HUD font: no SDL_ttf dependency or external font files.
const unsigned char* glyph(char c){switch(c){
case 'A': {static constexpr unsigned char v[7]={14,17,17,31,17,17,17};return v;}
case 'B': {static constexpr unsigned char v[7]={30,17,17,30,17,17,30};return v;}
case 'C': {static constexpr unsigned char v[7]={15,16,16,16,16,16,15};return v;}
case 'D': {static constexpr unsigned char v[7]={30,17,17,17,17,17,30};return v;}
case 'E': {static constexpr unsigned char v[7]={31,16,16,30,16,16,31};return v;}
case 'F': {static constexpr unsigned char v[7]={31,16,16,30,16,16,16};return v;}
case 'G': {static constexpr unsigned char v[7]={15,16,16,23,17,17,15};return v;}
case 'H': {static constexpr unsigned char v[7]={17,17,17,31,17,17,17};return v;}
case 'I': {static constexpr unsigned char v[7]={31,4,4,4,4,4,31};return v;}
case 'J': {static constexpr unsigned char v[7]={7,2,2,2,18,18,12};return v;}
case 'K': {static constexpr unsigned char v[7]={17,18,20,24,20,18,17};return v;}
case 'L': {static constexpr unsigned char v[7]={16,16,16,16,16,16,31};return v;}
case 'M': {static constexpr unsigned char v[7]={17,27,21,21,17,17,17};return v;}
case 'N': {static constexpr unsigned char v[7]={17,25,21,19,17,17,17};return v;}
case 'O': {static constexpr unsigned char v[7]={14,17,17,17,17,17,14};return v;}
case 'P': {static constexpr unsigned char v[7]={30,17,17,30,16,16,16};return v;}
case 'Q': {static constexpr unsigned char v[7]={14,17,17,17,21,18,13};return v;}
case 'R': {static constexpr unsigned char v[7]={30,17,17,30,20,18,17};return v;}
case 'S': {static constexpr unsigned char v[7]={15,16,16,14,1,1,30};return v;}
case 'T': {static constexpr unsigned char v[7]={31,4,4,4,4,4,4};return v;}
case 'U': {static constexpr unsigned char v[7]={17,17,17,17,17,17,14};return v;}
case 'V': {static constexpr unsigned char v[7]={17,17,17,17,17,10,4};return v;}
case 'W': {static constexpr unsigned char v[7]={17,17,17,21,21,21,10};return v;}
case 'X': {static constexpr unsigned char v[7]={17,17,10,4,10,17,17};return v;}
case 'Y': {static constexpr unsigned char v[7]={17,17,10,4,4,4,4};return v;}
case 'Z': {static constexpr unsigned char v[7]={31,1,2,4,8,16,31};return v;}
case '1': {static constexpr unsigned char v[7]={4,12,4,4,4,4,14};return v;}
case '2': {static constexpr unsigned char v[7]={14,17,1,2,4,8,31};return v;}
case '3': {static constexpr unsigned char v[7]={30,1,1,14,1,1,30};return v;}
case '0': {static constexpr unsigned char v[7]={14,17,19,21,25,17,14};return v;}
case '4': {static constexpr unsigned char v[7]={2,6,10,18,31,2,2};return v;}
case '5': {static constexpr unsigned char v[7]={31,16,16,30,1,1,30};return v;}
case '6': {static constexpr unsigned char v[7]={14,16,16,30,17,17,14};return v;}
case '7': {static constexpr unsigned char v[7]={31,1,2,4,8,8,8};return v;}
case '8': {static constexpr unsigned char v[7]={14,17,17,14,17,17,14};return v;}
case '9': {static constexpr unsigned char v[7]={14,17,17,15,1,1,14};return v;}
case '/': {static constexpr unsigned char v[7]={1,1,2,4,8,16,16};return v;}
case '-': {static constexpr unsigned char v[7]={0,0,0,31,0,0,0};return v;}
case '.': {static constexpr unsigned char v[7]={0,0,0,0,0,12,12};return v;}
case ':': {static constexpr unsigned char v[7]={0,12,12,0,12,12,0};return v;}
case '+': {static constexpr unsigned char v[7]={0,4,4,31,4,4,0};return v;}
default:{static constexpr unsigned char blank[7]={};return blank;}}}
void hudText(const std::string& str,int x,int y,int scale){
 auditedBegin(GL_QUADS);
 for(char c:str){const unsigned char* g=glyph(c);for(int row=0;row<7;++row)for(int col=0;col<5;++col)
 if(g[row]&(1<<(4-col))){int xx=x+col*scale,yy=y+row*scale;
 glVertex2i(xx,yy);glVertex2i(xx+scale,yy);glVertex2i(xx+scale,yy+scale);glVertex2i(xx,yy+scale);}
 x+=6*scale;}
 auditedEnd();}
void drawControls(int width,int height,const sector::Game& game){
 glDisable(GL_DEPTH_TEST);glDisable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);glDisable(GL_BLEND);
 glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,width,height,0,-1,1);
 glMatrixMode(GL_MODELVIEW);glLoadIdentity();
 int scale=std::max(1,std::min(3,(width-32)/250));
 const int lineHeight=9*scale, count=16;
 const int panelWidth=std::min(width-16,252*scale),panelHeight=std::min(height-16,(count*9+10)*scale);
 const int x=(width-panelWidth)/2,y=(height-panelHeight)/2;
 glColor3f(.035f,.055f,.09f);auditedBegin(GL_QUADS);
 glVertex2i(x,y);glVertex2i(x+panelWidth,y);glVertex2i(x+panelWidth,y+panelHeight);glVertex2i(x,y+panelHeight);auditedEnd();
 glColor3f(.35f,.75f,.95f);glLineWidth(2);auditedBegin(GL_LINE_LOOP);
 glVertex2i(x,y);glVertex2i(x+panelWidth,y);glVertex2i(x+panelWidth,y+panelHeight);glVertex2i(x,y+panelHeight);auditedEnd();
 static const char* lines[]={
  "RETRO FPS FACTORY - CONTROLS",
  "W / S   MOVE FORWARD / BACK",
  "A / D   STRAFE LEFT / RIGHT",
  "MOUSE   LOOK AND AIM - NEVER INVERTED",
  "LEFT CLICK   FIRE",
  "1 / 2   SELECT WEAPON",
  "E   OPEN / CLOSE DOOR / UNLOCK",
  "N   GENERATE NEW GAME",
  "R   RELOAD / F5 RESTART LEVEL",
  "F1   RELEASE / CAPTURE MOUSE",
  "F2 / F3   MOUSE SENSITIVITY DOWN / UP",
  "ESC   QUIT GAME",
  "TAB   HOLD TO SHOW THIS SCREEN",
  "SEED AND LEVEL STATS BELOW",
  "CYAN DOOR / GOLD LOCKED DOOR",
  "FRESH RANDOM GAME ON EACH LAUNCH"
 };
 for(int i=0;i<count;++i){int yy=y+(5+i*9)*scale;if(yy+7*scale>y+panelHeight)break;
 glColor3f(i==0?1.f:.83f,i==0?.8f:.88f,i==0?.25f:.92f);
 hudText(lines[i],x+6*scale,yy,scale);}
 glColor3f(.35f,.9f,.6f);
 int remaining=0;for(const auto& a:game.actors)if(a.active&&a.type==sector::ActorType::Enemy)++remaining;
 const int statusY=std::min(height-20,y+panelHeight+8);
 hudText("HP "+std::to_string(game.health)+" AMMO "+std::to_string(game.ammo)+" KEYS "+std::to_string(game.keys)+" KILLS "+std::to_string(game.kills),x,statusY,scale);
 if(statusY+18*scale<height)hudText("WEAPON "+std::to_string(game.weapon+1)+" ENEMIES "+std::to_string(remaining),x,statusY+9*scale,scale);
 if(statusY+27*scale<height)hudText(game.completed?"OBJECTIVE COMPLETE":sector::objectiveLabel(game),x,statusY+18*scale,scale);
 if(statusY+36*scale<height)hudText("GAME "+std::to_string(game.factorySeed)+" LEVEL "+std::to_string(game.seed)+" ROOMS "+std::to_string(game.world.rooms.size())+" DOORS "+std::to_string(game.doors.size())+" SECRETS "+std::to_string(game.secretsFound),x,statusY+27*scale,scale);
}
}
// Benchmark-only frame distribution. Store at most 1 MiB and never report a
// truncated run as complete. Sorting and logging happen after the game loop.
class BenchmarkFrameTimes {
 static constexpr std::size_t limit=131072;
 std::vector<double> samples;
 bool invalid=false;
public:
 void start(){samples.reserve(limit);}
 void add(double ms){
  if(invalid)return;
  if(samples.size()>=limit||!std::isfinite(ms)||ms<=0.){invalid=true;return;}
  samples.push_back(ms);
 }
 void report(std::FILE* out){
  if(invalid||samples.empty()){
   std::fprintf(out,"FPS_FRAME_DISTRIBUTION: unavailable (invalid, empty or over capacity)\n");
   return;
  }
  std::sort(samples.begin(),samples.end());
  const auto n=samples.size();
  const double median=n%2?samples[n/2]:samples[n/2-1]*.5+samples[n/2]*.5;
  const double p95=samples[(95*n+99)/100-1];
  std::fprintf(out,"FPS_FRAME_DISTRIBUTION: frames=%zu median_ms=%.6f p95_ms=%.6f ",n,median,p95);
  if(n<100){std::fprintf(out,"one_percent_low_fps=unavailable\n");return;}
  const auto tail=(n+99)/100;
  double sum=0.;
  for(auto i=n-tail;i<n;++i)sum+=samples[i];
  // Reciprocal of the mean duration of the slowest ceil(1% of frames).
  std::fprintf(out,"one_percent_low_fps=%.6f slowest_frames=%zu\n",1000.*tail/sum,tail);
 }
};
// End benchmark frame distribution
int main(int argc,char**argv){for(int i=1;i<argc;++i)if(std::string(argv[i])=="--version"){std::puts(sectorBuildIdentity);return 0;}uint32_t seed=std::random_device{}();bool validateOnly=false;std::string capturePath;std::string geometryReportPath;int captureCathedralRoom=-1;double captureYawDegrees=0.0;double capturePitchDegrees=0.0;int autoBenchmarkSeconds=0;for(int i=1;i<argc;++i)if(std::string(argv[i])=="--validate")validateOnly=true;for(int i=1;i<argc;++i)if(std::string(argv[i])=="--capture"&&i+1<argc)capturePath=argv[++i];for(int i=1;i<argc;++i)if(std::string(argv[i])=="--geometry-report"&&i+1<argc)geometryReportPath=argv[++i];for(int i=1;i<argc;++i)if(std::string(argv[i])=="--seed"&&i+1<argc)seed=(uint32_t)std::strtoul(argv[++i],nullptr,10);for(int i=1;i<argc;++i)if(std::string(argv[i])=="--capture-cathedral-room"&&i+1<argc)captureCathedralRoom=std::atoi(argv[++i]);for(int i=1;i<argc;++i)if(std::string(argv[i])=="--capture-yaw-deg"&&i+1<argc)captureYawDegrees=std::atof(argv[++i]);for(int i=1;i<argc;++i)if(std::string(argv[i])=="--capture-pitch-deg"&&i+1<argc)capturePitchDegrees=std::clamp(std::atof(argv[++i]),-68.0,68.0);for(int i=1;i<argc;++i)if(std::string(argv[i])=="--benchmark-seconds"&&i+1<argc)autoBenchmarkSeconds=std::clamp(std::atoi(argv[++i]),5,300);for(int i=1;i<argc;++i)if(std::string(argv[i])=="--game"&&i+1<argc)packageDir=argv[++i];
 // Fixed render workload: simulation stays at its seeded initial state.
 bool cathedralSweep=false, quickSweep=false;
 int regressionFrames=0;std::string regressionCsv;
 for(int i=1;i<argc;++i){
  const std::string arg=argv[i];
  if(arg=="--quick-sweep")quickSweep=true;
  if(arg=="--cathedral-sweep")cathedralSweep=true;
  if(arg=="--regression-frames" && i+1<argc){
   char* end=nullptr;const long n=std::strtol(argv[++i],&end,10);
   if(!end || *end || n<1 || n>100000){std::fprintf(stderr,"Invalid regression frame count\n");return 64;}
   regressionFrames=int(n);
  }
  if(arg=="--regression-csv" && i+1<argc)regressionCsv=argv[++i];
 }
 if((regressionFrames>0)!=!regressionCsv.empty()){std::fprintf(stderr,"Use --regression-frames N --regression-csv PATH together\n");return 64;}
 auto settings=loadSettings();auto profile=factory::generate(seed);
 if(!packageDir.empty()){std::string error;if(!factory::loadGame(packageDir,profile,&error)){std::fprintf(stderr,"Game package: %s\n",error.c_str());return 5;}}auto game=sector::newGame(profile.levelSeed);factory::apply(game,profile);auto& w=game.world;if(!sector::structurallyConnected(game)){std::fputs("Sector connectivity invalid\n",stderr);return 4;}if(validateOnly){
  size_t cathedralRooms=0, vaultedRooms=0, unvaultedCathedrals=0;
  for(const auto& room:w.rooms){
   if(room.kind==72 || room.kind==73){
    ++cathedralRooms;
    // v2.28: count the actual vault eligibility after the footprint gate.
  if(roomHasVaultCanopy(room)||roomUsesAdaptiveVault(room))++vaultedRooms;
    else ++unvaultedCathedrals;
   }
  }
  // v2.57.5: export actual generated room/wall topology for reproducible
  // diagnosis. No geometry is removed or altered by this diagnostic.
  if(!geometryReportPath.empty()){
   FILE* report=std::fopen(geometryReportPath.c_str(),"w");
   if(!report){std::fprintf(stderr,"Cannot write geometry report: %s\n",geometryReportPath.c_str());return 6;}
   std::fprintf(report,"seed,room,kind,vault_eligible,wall,neighbor,length,ceil,lintel,sill,lower_clearance_start,lower_clearance_end,header_height,flags,min_clearance,max_clearance,min_sample\n");
   size_t suspect=0;
   for(size_t ri=0;ri<w.rooms.size();++ri){const auto& room=w.rooms[ri];
    for(size_t wi=0;wi<room.walls.size();++wi){const auto& wall=room.walls[wi];
     const auto d=wall.b-wall.a;const double length=std::sqrt(sector::len2(d));
     const bool portal=wall.neighbor>=0 && size_t(wall.neighbor)<w.rooms.size();
     const double neighborCeil=portal?w.rooms[wall.neighbor].ceil:room.ceil;
     const double upper=portal?std::min({room.ceil,neighborCeil,wall.lintel>0?wall.lintel:1e6}):room.ceil;
     const double lower=portal?std::max({room.floorAt(wall.a),w.rooms[wall.neighbor].floorAt(wall.a),wall.sill}):room.floorAt(wall.a);
     // v2.312: evaluate both portal endpoints. A single-endpoint report
     // concealed sloped floors and could mislabel a narrow opening as safe.
     const double lowerEnd=portal?std::max({room.floorAt(wall.b),w.rooms[wall.neighbor].floorAt(wall.b),wall.sill}):room.floorAt(wall.b);
     const double clearanceStart=upper-lower;
     const double clearanceEnd=upper-lowerEnd;
     // v2.313: endpoint-only audits miss a raised floor ridge midway
     // through a doorway. Sample the full shared opening on both sides.
     double minimumClearance=std::min(clearanceStart,clearanceEnd);
     double maximumClearance=std::max(clearanceStart,clearanceEnd);
     int minimumSample=minimumClearance==clearanceStart?0:8;
     if(portal){
      for(int sample=1;sample<8;++sample){
       const double t=double(sample)/8.0;
       const sector::V point=wall.a+d*t;
       const double floorHeight=std::max({room.floorAt(point),w.rooms[wall.neighbor].floorAt(point),wall.sill});
       const double clearance=upper-floorHeight;
       if(clearance<minimumClearance){minimumClearance=clearance;minimumSample=sample;}
       maximumClearance=std::max(maximumClearance,clearance);
      }
     }
     const bool closedPortal=portal && minimumClearance<=.01;
     const bool unevenPortal=portal && maximumClearance-minimumClearance>.35;
     const bool interiorObstruction=portal && minimumSample>0 && minimumSample<8 && minimumClearance<.30;
     const bool largeHeader=portal && room.ceil-upper>1.0 && length>.8;
     if(closedPortal||largeHeader||unevenPortal||interiorObstruction)++suspect;
     const char* portalFlag=closedPortal?"CLOSED_PORTAL":largeHeader?"LARGE_PORTAL_HEADER":interiorObstruction?"INTERIOR_PORTAL_OBSTRUCTION":unevenPortal?"UNEVEN_PORTAL_CLEARANCE":"OK";
     std::fprintf(report,"%u,%zu,%d,%d,%zu,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%s,%.5f,%.5f,%d\n",seed,ri,room.kind,int(roomHasVaultCanopy(room)||roomUsesAdaptiveVault(room)),wi,wall.neighbor,length,room.ceil,wall.lintel,wall.sill,clearanceStart,clearanceEnd,room.ceil-upper,portalFlag,minimumClearance,maximumClearance,minimumSample);
    }
   }
   std::fclose(report);
   std::printf("GEOMETRY_REPORT: %s suspect_walls=%zu (candidates, not confirmed visual defects)\n",geometryReportPath.c_str(),suspect);
  }
  std::printf("Sector generation OK: seed=%u rooms=%zu goalRoom=%d\n",seed,w.rooms.size(),w.goalRoom);
  std::printf("Cathedral geometry diagnostic: cathedral_rooms=%zu vault_eligible=%zu cathedral_without_vault=%zu\n",
              cathedralRooms,vaultedRooms,unvaultedCathedrals);
  return 0;
 }
 if(cathedralSweep){
  if(regressionFrames<8 || regressionFrames%4 || !capturePath.empty())return 64;
  double bestArea=0;
  for(size_t i=0;i<w.rooms.size();++i){
   const auto& room=w.rooms[i];
   if(room.outdoor || (room.kind!=72 && room.kind!=73) || sector::locate(w,room.center)!=int(i))continue;
   double twiceArea=0;
   for(const auto& wall:room.walls)twiceArea+=wall.a.x*wall.b.y-wall.b.x*wall.a.y;
   if(std::abs(twiceArea)>bestArea){bestArea=std::abs(twiceArea);captureCathedralRoom=int(i);}
  }
  if(captureCathedralRoom<0){std::fprintf(stderr,"No suitable cathedral for seed %u\n",seed);return 6;}
 }
 if((cathedralSweep || !capturePath.empty())&&captureCathedralRoom>=0){
  // Explicit room index, never silently fall back to the player's spawn.
  if(static_cast<size_t>(captureCathedralRoom)>=w.rooms.size() ||
     (w.rooms[captureCathedralRoom].kind!=72 && w.rooms[captureCathedralRoom].kind!=73)){
   std::fprintf(stderr,"CAPTURE_FAIL: room %d is not a cathedral room\n",captureCathedralRoom);return 6;
  }
  const auto& target=w.rooms[captureCathedralRoom];
  if(sector::locate(w,target.center)!=captureCathedralRoom){
   std::fprintf(stderr,"CAPTURE_FAIL: cathedral room %d center is not inside room\n",captureCathedralRoom);return 7;
  }
  game.player=target.center;
  game.yaw=sector::wrappedYaw(captureYawDegrees*3.14159265358979323846/180.0);
  std::fprintf(stderr,"CAPTURE_CAMERA: room=%d x=%.5f y=%.5f yaw_deg=%.1f pitch_deg=%.1f\n",captureCathedralRoom,game.player.x,game.player.y,captureYawDegrees,capturePitchDegrees);
 }
 if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS|SDL_INIT_AUDIO)){std::fprintf(stderr,"SDL: %s\n",SDL_GetError());return 1;}SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE,8);SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,cathedralSweep?1:2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,cathedralSweep?0:SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);SDL_Window* win=SDL_CreateWindow(RETRO_FPS_WINDOW_TITLE,1280,720,SDL_WINDOW_OPENGL|SDL_WINDOW_RESIZABLE);if(!win){SDL_Quit();return 2;}auto ctx=SDL_GL_CreateContext(win);if(!ctx){std::fprintf(stderr,"GL context: %s\n",SDL_GetError());SDL_DestroyWindow(win);SDL_Quit();return 3;}SDL_GL_SetSwapInterval(1);WallBufferScope wallBufferScope;reportWallVboCapability();factoryPalette=profile.rgb;artSeed=game.factorySeed;auto art=createArt();Sound sound;SDL_SetWindowRelativeMouseMode(win,true);bool hasFocus=true,ignoreNextMouse=true;double pitch=(!capturePath.empty()?capturePitchDegrees*3.14159265358979323846/180.0:0.0),animation=0,flash=0,ambientClock=0;bool showControls=false;bool wasFire=false;int lastHealth=game.health,lastPickups=0;bool running=true;Uint64 prev=SDL_GetTicks();
// Emit real sector benchmark context once, outside measurement and normal gameplay.
const auto reportBenchmarkContext=[&](const char* mode,double cameraPitch){
 const auto glText=[](GLenum name){const auto* value=glGetString(name);return value?reinterpret_cast<const char*>(value):"unknown";};
 int pixelWidth=0,pixelHeight=0,swapInterval=0;
 const bool sizeKnown=SDL_GetWindowSizeInPixels(win,&pixelWidth,&pixelHeight);
 const bool swapKnown=SDL_GL_GetSwapInterval(&swapInterval);
 std::fprintf(stderr,"FPS_BENCHMARK_DEVICE: vendor=%s | renderer=%s | gl_version=%s\n",
              glText(GL_VENDOR),glText(GL_RENDERER),glText(GL_VERSION));
 std::fprintf(stderr,"FPS_BENCHMARK_CONTEXT: mode=%s seed=%u level_seed=%u room=%d position=(%.9f,%.9f) yaw_rad=%.9f pitch_rad=%.9f fov_rad=%.9f drawable=%dx%d size_known=%d swap_interval=%d swap_known=%d\n",
              mode,seed,profile.levelSeed,sector::locate(game.world,game.player),game.player.x,game.player.y,game.yaw,cameraPitch,settings.fov,
              pixelWidth,pixelHeight,int(sizeKnown),swapInterval,int(swapKnown));
};
// Regression mode deliberately bypasses input, audio, simulation and wall-clock animation.
// A complete camera revolution has identical poses regardless of machine speed.
if(regressionFrames>0){
 std::ofstream out(regressionCsv,std::ios::trunc);
 if(!out){std::fprintf(stderr,"Cannot open regression CSV\n");return 74;}
 SDL_GL_SetSwapInterval(0);
 int width=0,height=0;SDL_GetWindowSizeInPixels(win,&width,&height);
 out<<"seed,frame,width,height,frame_ms,gl_submissions,architectural_primitives\n";
 const double hz=double(SDL_GetPerformanceFrequency());
 const double initialYaw=game.yaw;
 const double sweepPitch=cathedralSweep?capturePitchDegrees*3.14159265358979323846/180.:0.;
 reportBenchmarkContext(cathedralSweep?"cathedral-sweep":"fixed-regression",sweepPitch);
 if(cathedralSweep)std::fprintf(stderr,"Renderer: %s, GL %s\n",glGetString(GL_RENDERER),glGetString(GL_VERSION));
 auto arrayStart=cachedWallArrayBatches;
 auto vboBatchesStart=wallBuffers.batches,vboHitsStart=wallBuffers.hits;
 auto vboUploadedStart=wallBuffers.uploaded,vboFallbacksStart=wallBuffers.fallbacks;
 for(int frame=(cathedralSweep && quickSweep ? -2 : -60);frame<regressionFrames;++frame){
  if(frame==0){arrayStart=cachedWallArrayBatches;vboBatchesStart=wallBuffers.batches;vboHitsStart=wallBuffers.hits;
   vboUploadedStart=wallBuffers.uploaded;vboFallbacksStart=wallBuffers.fallbacks;}
  SDL_PumpEvents();
  const int pose=frame<0?0:frame;
  game.yaw=sector::wrappedYaw(initialYaw+6.283185307179586*double(pose)/regressionFrames);
  const int room=sector::locate(game.world,game.player);
  const double eye=(room>=0?game.world.rooms[room].floorAt(game.player):0)+1.62;
  frameRenderCounters={};
  const Uint64 start=SDL_GetPerformanceCounter();
  const auto arraysBefore=cachedWallArrayBatches;
  const auto verticesBefore=cachedWallArrayVertices;
  render(game,sweepPitch,eye,width,height,art,settings,0.,0.);
  if(cathedralSweep && frame>=0 && frame%(regressionFrames/4)==0){
   if(cachedWallArraysEnabled())std::fprintf(stderr,"CACHED_WALL_ARRAY_CAPTURE: frame=%d batches=%llu vertices=%llu\n",
    frame,static_cast<unsigned long long>(cachedWallArrayBatches-arraysBefore),
    static_cast<unsigned long long>(cachedWallArrayVertices-verticesBefore));
   // The paired renders are outside the measured workload. Do not mix readback
   // latency or a second scene into the frame timing or submission counts.
   const auto saveView=[&](const char* suffix){
    std::vector<unsigned char> data(size_t(width)*height*4);
    glReadBuffer(GL_BACK);
    glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,data.data());
    for(int y=0;y<height/2;++y)
     std::swap_ranges(data.begin()+y*width*4,data.begin()+(y+1)*width*4,data.begin()+(height-1-y)*width*4);
    auto* surface=SDL_CreateSurfaceFrom(width,height,SDL_PIXELFORMAT_RGBA32,data.data(),width*4);
    if(!surface)return false;
    auto* rgb=SDL_ConvertSurface(surface,SDL_PIXELFORMAT_RGB24);
    SDL_DestroySurface(surface);
    if(!rgb)return false;
    const auto path=regressionCsv+"-"+std::to_string(frame)+suffix+".bmp";
    bool ok=SDL_SaveBMP(rgb,path.c_str());
    SDL_DestroySurface(rgb);
    return ok;
   };
   if(!saveView("-normal"))return 74;
  const auto optimized=frameRenderCounters;
  referenceDraw=true;
  frameRenderCounters={};
  render(game,sweepPitch,eye,width,height,art,settings,0.,0.);
  referenceDraw=false;
  if(!saveView("-reference"))return 74;
  std::ofstream pairs(regressionCsv+".pairs",std::ios::app);
  pairs<<frame<<','<<optimized.submissions<<','<<frameRenderCounters.submissions<<','
       <<optimized.architecturalPrimitives<<','<<frameRenderCounters.architecturalPrimitives<<'\n';
  frameRenderCounters={};
   sectorOrnamentVisible=false;
   render(game,sweepPitch,eye,width,height,art,settings,0.,0.);
   sectorOrnamentVisible=true;
   if(!saveView("-control"))return 74;
   frameRenderCounters={};
   render(game,sweepPitch,eye,width,height,art,settings,0.,0.);
   if(!saveView("-restored"))return 74;
   SDL_GL_SwapWindow(win);
   continue;
  }
  SDL_GL_SwapWindow(win);
  const double ms=1000.*double(SDL_GetPerformanceCounter()-start)/hz;
  if(frame>=0)out<<seed<<','<<frame<<','<<width<<','<<height<<','<<ms<<','
   <<frameRenderCounters.submissions<<','<<frameRenderCounters.architecturalPrimitives<<'\n';
 }
 if(wallVboEnabled())std::fprintf(stderr,"WALL_VBO_MEASURED: batches=%llu hits=%llu uploaded_bytes=%llu buffers=%zu fallbacks=%llu\n",
   static_cast<unsigned long long>(wallBuffers.batches-vboBatchesStart),static_cast<unsigned long long>(wallBuffers.hits-vboHitsStart),
   static_cast<unsigned long long>(wallBuffers.uploaded-vboUploadedStart),wallBuffers.count(),static_cast<unsigned long long>(wallBuffers.fallbacks-vboFallbacksStart));
 if(wallVboEnabled())std::fprintf(stderr,"WALL_VBO_TOTAL_INCLUDING_WARMUP: batches=%llu hits=%llu uploaded_bytes=%llu buffers=%zu fallbacks=%llu\n",
   static_cast<unsigned long long>(wallBuffers.batches),static_cast<unsigned long long>(wallBuffers.hits),
   static_cast<unsigned long long>(wallBuffers.uploaded),wallBuffers.count(),static_cast<unsigned long long>(wallBuffers.fallbacks));
 if(cachedWallArraysEnabled())std::fprintf(stderr,"CACHED_WALL_ARRAY_SWEEP: batches=%llu\n",
   static_cast<unsigned long long>(cachedWallArrayBatches-arrayStart));
 out.flush();const bool ok=bool(out);
 sound.close();wallBuffers.releaseAll();SDL_GL_DestroyContext(ctx);SDL_DestroyWindow(win);SDL_Quit();
 return ok?0:74;
}
// v2.444: FPS instrumentation in the ACTUAL cathedral/sector executable.
// Opt-in and excluded from normal gameplay to avoid per-frame disk writes.
const bool fpsBenchmark=autoBenchmarkSeconds>0 || [](){const char* e=std::getenv("RETRO_FPS_BENCHMARK");return e&&std::strcmp(e,"1")==0;}();
BenchmarkFrameTimes benchmarkTimes;
if(fpsBenchmark)benchmarkTimes.start();
std::ofstream fpsCsv;
if(fpsBenchmark){fpsCsv.open("retro_fps_sector_fps.csv",std::ios::trunc);
 reportBenchmarkContext("interactive",pitch);
 fpsCsv<<"elapsed_s,frames,average_fps,average_frame_ms,max_frame_ms,frames_over_33ms,frames_over_50ms,average_render_submit_ms,average_swap_wait_ms,max_render_submit_ms,average_gl_submissions,max_gl_submissions,average_architectural_primitives,max_architectural_primitives\n";
 std::fprintf(stderr,"FPS_BENCHMARK_STARTED: sector renderer; samples every 5 seconds\n");
 std::fprintf(stderr,"FPS_BENCHMARK_WALL_CACHE: %s\n",cachedWallArraysEnabled()?"enabled":"disabled");}
Uint64 fpsWindowStart=SDL_GetPerformanceCounter(),fpsPrevious=fpsWindowStart;
const Uint64 autoBenchmarkStart=fpsWindowStart;
const double fpsCounterHz=double(SDL_GetPerformanceFrequency());
unsigned fpsFrames=0,fpsSlow33=0,fpsSlow50=0;
double fpsTotalMs=0.,fpsMaxMs=0.;
// v2.453: isolate CPU draw submission from buffer swap/VSync in the actual
// sector executable. Never call glFinish: GPU synchronization would distort
// the measurements. Both phases use the same SDL high-resolution clock.
double fpsRenderTotalMs=0.,fpsSwapTotalMs=0.,fpsRenderMaxMs=0.;
Uint64 fpsDrawBegin=0,fpsSwapBegin=0;
std::uint64_t fpsSubmissions=0,fpsMaxSubmissions=0,fpsPrimitives=0,fpsMaxPrimitives=0;
// Flush only completed frames, including the final partial sample on exit.
auto flushFpsSample=[&](Uint64 fpsNow){
  if(!fpsFrames)return;
  const double windowSeconds=double(fpsNow-fpsWindowStart)/fpsCounterHz;
   const unsigned measured=fpsFrames;
   const double averageFps=windowSeconds>0?double(measured)/windowSeconds:0.;
   fpsCsv<<windowSeconds<<','<<measured<<','<<averageFps<<','
    <<(measured?fpsTotalMs/measured:0.)<<','<<fpsMaxMs<<','<<fpsSlow33<<','<<fpsSlow50<<','
    <<(measured?fpsRenderTotalMs/measured:0.)<<','
    <<(measured?fpsSwapTotalMs/measured:0.)<<','<<fpsRenderMaxMs<<','
    <<(measured?double(fpsSubmissions)/measured:0.)<<','<<fpsMaxSubmissions<<','
    <<(measured?double(fpsPrimitives)/measured:0.)<<','<<fpsMaxPrimitives<<'\n';
   fpsCsv.flush();
   std::fprintf(stderr,"FPS_BENCHMARK: %.1f FPS, %.2f ms avg, %.2f ms max, %u frames >33ms, GL submissions %.1f avg/%llu max, architecture %.1f avg/%llu max\n",
    averageFps,measured?fpsTotalMs/measured:0.,fpsMaxMs,fpsSlow33,
    double(fpsSubmissions)/measured,static_cast<unsigned long long>(fpsMaxSubmissions),
    double(fpsPrimitives)/measured,static_cast<unsigned long long>(fpsMaxPrimitives));
   fpsWindowStart=fpsNow;fpsFrames=0;fpsTotalMs=0.;fpsMaxMs=0.;fpsSlow33=0;fpsSlow50=0;
   fpsRenderTotalMs=0.;fpsSwapTotalMs=0.;fpsRenderMaxMs=0.;
   fpsSubmissions=0;fpsMaxSubmissions=0;fpsPrimitives=0;fpsMaxPrimitives=0;
};
while(running){
 // Start frame timing after setup; aggregate workload and timings after swap.
 if(fpsBenchmark)fpsPrevious=SDL_GetPerformanceCounter();
if(autoBenchmarkSeconds>0 && double(SDL_GetPerformanceCounter()-autoBenchmarkStart)/double(SDL_GetPerformanceFrequency())>=autoBenchmarkSeconds)running=false;
SDL_Event e;while(SDL_PollEvent(&e)){if(e.type==SDL_EVENT_QUIT)running=false;if(e.type==SDL_EVENT_KEY_DOWN&&e.key.key==SDLK_ESCAPE){SDL_SetWindowRelativeMouseMode(win,false);running=false;}if(e.type==SDL_EVENT_WINDOW_FOCUS_GAINED){hasFocus=true;ignoreNextMouse=true;SDL_SetWindowRelativeMouseMode(win,true);}if(e.type==SDL_EVENT_WINDOW_FOCUS_LOST){hasFocus=false;ignoreNextMouse=true;SDL_SetWindowRelativeMouseMode(win,false);}if(e.type==SDL_EVENT_MOUSE_MOTION&&hasFocus&&SDL_GetWindowRelativeMouseMode(win)){
 if(ignoreNextMouse){ignoreNextMouse=false;continue;}
 // Limit aberrant deltas after focus changes; yaw is wrapped to avoid long-session precision drift.
 double dx=std::clamp(double(e.motion.xrel),-180.,180.);
 double dy=std::clamp(double(e.motion.yrel),-180.,180.);
 game.yaw=sector::wrappedYaw(game.yaw+sector::mouseYawDelta(dx,settings.sensitivity));
 pitch=std::clamp(pitch+sector::mousePitchDelta(dy,settings.sensitivity),-1.2,1.2);
}if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&e.button.button==SDL_BUTTON_LEFT&&SDL_GetWindowRelativeMouseMode(win)){if(sector::fire(game)){sound.play(game.weapon==0?0:5);if(game.lastShotHit)sound.play(1);flash=.12;}}if(e.type==SDL_EVENT_KEY_DOWN&&e.key.key==SDLK_TAB)showControls=true;
if(e.type==SDL_EVENT_KEY_UP&&e.key.key==SDLK_TAB)showControls=false;
if(e.type==SDL_EVENT_KEY_DOWN&&e.key.key==SDLK_R){sector::reload(game);}
if(e.type==SDL_EVENT_KEY_DOWN&&e.key.key==SDLK_E){if(sector::useDoor(game)||sector::interact(game))sound.play(2);}
if(e.type==SDL_EVENT_KEY_DOWN&&e.key.key==SDLK_1)sector::selectWeapon(game,0);
if(e.type==SDL_EVENT_KEY_DOWN&&e.key.key==SDLK_2)sector::selectWeapon(game,1);
if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat&&e.key.key==SDLK_F8){
 sectorArchitectureDiagnostic=sectorArchitectureDiagnostic==1?0:1;
 std::fprintf(stderr,"SECTOR ARCHITECTURE DIAGNOSTIC F8 mode=%d\n",sectorArchitectureDiagnostic);
}
if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat&&e.key.key==SDLK_F9){
 sectorArchitectureDiagnostic=sectorArchitectureDiagnostic==2?0:2;
 std::fprintf(stderr,"SECTOR ARCHITECTURE DIAGNOSTIC F9 mode=%d\n",sectorArchitectureDiagnostic);
}
if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat&&e.key.key==SDLK_F10){
 sectorDoorHeaderVisible=!sectorDoorHeaderVisible;
 std::fprintf(stderr,"SECTOR DOOR HEADER F10 visible=%d\\n",int(sectorDoorHeaderVisible));
}
if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat&&e.key.key==SDLK_F11){
 sectorVaultSeamsVisible=!sectorVaultSeamsVisible;
 std::fprintf(stderr,"SECTOR F11 sectorVaultSeamsVisible=%d\n",int(sectorVaultSeamsVisible));
}
if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat&&e.key.key==SDLK_F12){
 sectorPortalHeadersVisible=!sectorPortalHeadersVisible;
 std::fprintf(stderr,"SECTOR F12 sectorPortalHeadersVisible=%d\n",int(sectorPortalHeadersVisible));
}
if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat&&e.key.key==SDLK_F13){
 sectorSolidWallsVisible=!sectorSolidWallsVisible;
 std::fprintf(stderr,"SECTOR F13 solid_wall_backing_visible=%d\n",int(sectorSolidWallsVisible));
}
if(e.type==SDL_EVENT_KEY_DOWN&&!e.key.repeat&&e.key.key==SDLK_F7){
 sectorOrnamentVisible=!sectorOrnamentVisible;
 std::fprintf(stderr,"SECTOR F7 sectorOrnamentVisible=%d\n",int(sectorOrnamentVisible));
}
if(e.type==SDL_EVENT_KEY_DOWN&&e.key.key==SDLK_F1){bool capture=!SDL_GetWindowRelativeMouseMode(win);SDL_SetWindowRelativeMouseMode(win,capture);ignoreNextMouse=capture;}
if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN&&e.button.button==SDL_BUTTON_LEFT&&hasFocus&&!SDL_GetWindowRelativeMouseMode(win)){SDL_SetWindowRelativeMouseMode(win,true);ignoreNextMouse=true;}
if(e.type==SDL_EVENT_KEY_DOWN&&e.key.key==SDLK_F2)settings.sensitivity=std::max(.0002,settings.sensitivity/1.25);
if(e.type==SDL_EVENT_KEY_DOWN&&e.key.key==SDLK_F3)settings.sensitivity=std::min(.02,settings.sensitivity*1.25);
if(e.type==SDL_EVENT_KEY_DOWN&&e.key.key==SDLK_N){seed=std::random_device{}();packageDir.clear();profile=factory::generate(seed);game=sector::newGame(profile.levelSeed);factory::apply(game,profile);SDL_SetWindowTitle(win,RETRO_FPS_WINDOW_TITLE);factoryPalette=profile.rgb;artSeed=game.factorySeed;{GLuint oldIds[]={art.cathedralFloor,art.cathedralFloorAlt,art.basalt,art.metal,art.wall,art.floor,art.ceiling,art.enemy,art.health,art.ammo,art.weapon,art.heavy,art.runner,art.weapon2,art.wallAlt,art.floorAlt,art.ceilingAlt,art.barrel,art.key,art.switchPanel,art.cache,art.prop,art.enemyBack,art.enemySide,art.enemyWalk,art.enemyAttack,art.ornament,art.spire,art.crystal,art.arch};glDeleteTextures(30,oldIds);}art=createArt();pitch=0;lastHealth=game.health;lastPickups=0;}
if(e.type==SDL_EVENT_KEY_DOWN&&e.key.key==SDLK_F5){game=sector::newGame(profile.levelSeed);factory::apply(game,profile);pitch=0;lastHealth=game.health;lastPickups=0;}}auto now=SDL_GetTicks();double dt=std::min(.05,(now-prev)/1000.);prev=now;const bool* keys=SDL_GetKeyboardState(nullptr);sector::MoveKeys pressed{keys[SDL_SCANCODE_W],keys[SDL_SCANCODE_S],keys[SDL_SCANCODE_A],keys[SDL_SCANCODE_D]};sector::V movement=sector::movementVector(game.yaw,pressed);if(hasFocus&&game.health>0&&sector::len2(movement)>0){game.player=sector::movePlayer(game,movement*(dt*settings.speed));}int width=1280,height=720;SDL_GetWindowSizeInPixels(win,&width,&height);int currentRoom=sector::locate(game.world,game.player);double eyeHeight=(currentRoom>=0?game.world.rooms[currentRoom].floorAt(game.player):0)+1.62;if(hasFocus)sector::tick(game,dt);animation+=dt;ambientClock+=dt;if(ambientClock>14){ambientClock=0;sound.play(4);}flash=std::max(0.,flash-dt);if(game.health<lastHealth)sound.play(3);if(game.pickups>lastPickups)sound.play(2);lastHealth=game.health;lastPickups=game.pickups;frameRenderCounters={};if(fpsBenchmark)fpsDrawBegin=SDL_GetPerformanceCounter();render(game,pitch,eyeHeight,width,height,art,settings,animation,flash);
// Interaction prompt uses exactly the same reach, distance and facing criteria as useDoor().
{const sector::Door* nearby=nullptr;double best=2.2*2.2;auto forward=sector::forwardVector(game.yaw);
 for(const auto& d:game.doors){auto delta=d.center-game.player;double d2=sector::len2(delta);if(d2<best&&sector::dot(delta,forward)>0){best=d2;nearby=&d;}}
 if(nearby){glDisable(GL_DEPTH_TEST);glDisable(GL_TEXTURE_2D);glDisable(GL_BLEND);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,width,height,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();glColor3f(1,.87f,.2f);
 const std::string prompt=nearby->locked&&game.keys==0?"LOCKED DOOR - FIND KEY":nearby->locked?"E - UNLOCK DOOR":nearby->open?"E - CLOSE DOOR":"E - OPEN DOOR";
 int scale=2;hudText(prompt,std::max(8,width/2-(int)prompt.size()*6*scale/2),std::max(16,height/2+35),scale);}}
 if(showControls)drawControls(width,height,game);
// Always-on build identity and explicit F8/F9 feedback in screen space.
glDisable(GL_DEPTH_TEST);glDisable(GL_FOG);glDisable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);
glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,width,height,0,-1,1);
glMatrixMode(GL_MODELVIEW);glLoadIdentity();
glColor3f(.05f,.08f,.11f);auditedBegin(GL_QUADS);
glVertex2i(8,8);glVertex2i(565,8);glVertex2i(565,57);glVertex2i(8,57);auditedEnd();
glColor3f(.45f,.98f,.87f);hudText(sectorBuildIdentity,16,14,2);
glColor3f(1.f,.92f,.55f);
hudText(sectorArchitectureDiagnostic==1?"F8 ARCHITECTURE VISIBLE THROUGH WALLS":
        sectorArchitectureDiagnostic==2?"F9 SOLID WALL BACKING HIDDEN":
        "NORMAL - F8 ARCHITECTURE / F9 WALL BACKING",16,36,1);
if(!capturePath.empty()){
 const int cw=1280,ch=720,pitch=cw*4;
 std::vector<unsigned char> pixels(size_t(pitch)*ch);
 glPixelStorei(GL_PACK_ALIGNMENT,1);
 // v2.59.173: capture-only renderer execution proof. Never affects normal gameplay.
 // A magenta 160x96 patch is drawn into the actual GL backbuffer, AFTER all
 // scene/HUD passes and BEFORE glReadPixels. If the captured image is unchanged,
 // the capture is stale or the expected executable/render path was not used.
 const char* visualProbe=std::getenv("RETRO_FPS_VISUAL_PROBE");
 if(visualProbe && std::string(visualProbe)=="1"){
  glDisable(GL_SCISSOR_TEST);
  glEnable(GL_SCISSOR_TEST);
  glScissor(cw-184,ch-120,160,96);
  glClearColor(1.f,0.f,1.f,1.f);
  glClear(GL_COLOR_BUFFER_BIT);
  glDisable(GL_SCISSOR_TEST);
  std::fprintf(stderr,"VISUAL_PROBE_V259170: magenta patch applied to GL capture buffer\n");
 }
 glReadPixels(0,0,cw,ch,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
 // v2.59.306: diagnostic-only depth occupancy from the ACTUAL cathedral renderer.
 // Distinguishes untouched depth (no depth-writing geometry) from surfaces
 // whose stencil ownership is unclassified. No normal gameplay changes.
 const char* depthEnv=std::getenv("RETRO_FPS_DEPTH_OCCUPANCY_PROBE");
 if(depthEnv && std::strcmp(depthEnv,"1")==0){
  std::vector<float> depths(size_t(cw)*ch,1.f);
  glReadPixels(0,0,cw,ch,GL_DEPTH_COMPONENT,GL_FLOAT,depths.data());
  unsigned clearCount=0,coveredCount=0;
  for(size_t i=0;i<depths.size();++i){
   // Exact 1.0 represents the cleared far plane in this GL_LEQUAL scene.
   const bool clear=depths[i]>=1.f;
   clearCount+=unsigned(clear);coveredCount+=unsigned(!clear);
   pixels[i*4+0]=clear?255:20;pixels[i*4+1]=clear?80:220;
   pixels[i*4+2]=clear?0:90;pixels[i*4+3]=255;
  }
  std::fprintf(stderr,"DEPTH_OCCUPANCY_PROBE: clear=%u covered=%u\n",clearCount,coveredCount);
 }
 // v2.59.308: capture-only roof-ray ownership samples. For pixels with
 // untouched depth, project a world ray toward the current camera-room ceiling
 // and report the containing sector. This is a hypothesis locator, not proof
 // that the ray should have hit a roof: walls, vault curvature and portals
 // can intervene. Keep the sample grid deterministic for A/B comparisons.
 const char* rayEnv=std::getenv("RETRO_FPS_ROOF_RAY_PROBE");
 if(rayEnv && std::strcmp(rayEnv,"1")==0){
  std::vector<float> rayDepth(size_t(cw)*ch,1.f);
  glReadPixels(0,0,cw,ch,GL_DEPTH_COMPONENT,GL_FLOAT,rayDepth.data());
  const int startRoom=sector::locate(game.world,game.player);
  const double ceiling=startRoom>=0?game.world.rooms[size_t(startRoom)].ceil:eyeHeight+3.0;
  const double fov=settings.fov,aspect=double(cw)/ch;
  const double sy=std::sin(game.yaw),cy=std::cos(game.yaw);
  const double rayPitchRadians=capturePitchDegrees*3.14159265358979323846/180.0;
  const double cp=std::cos(rayPitchRadians),sp=std::sin(rayPitchRadians);
  unsigned missing=0,covered=0,unprojectable=0;
  std::fprintf(stderr,"ROOF_RAY_PROBE: room=%d eye=%.4f ceiling=%.4f yaw=%.5f pitch=%.5f\n",startRoom,eyeHeight,ceiling,game.yaw,rayPitchRadians);
  for(int gy=0;gy<6;++gy)for(int gx=0;gx<12;++gx){
   const int px=(2*gx+1)*cw/24,py=(2*gy+1)*ch/12;
   const size_t pixel=size_t(py)*cw+px;
   const bool clear=rayDepth[pixel]>=1.f;
   if(clear)++missing;else ++covered;
   const double sx=(2.0*(px+.5)/cw-1.0)*aspect*std::tan(fov*.5);
   const double up=(2.0*(py+.5)/ch-1.0)*std::tan(fov*.5);
   // Sector world forward=(cos(yaw),sin(yaw)), right=(-sin(yaw),cos(yaw)).
   const double dx=cy*cp-sy*sx-cy*sp*up;
   const double dy=sy*cp+cy*sx-sy*sp*up;
   const double dz=sp+cp*up;
   // v2.59.313: trace the three-dimensional sightline through sector
   // boundaries. A portal is passable only at the ray's ACTUAL height
   // at that wall. Report the first obstruction, not a guessed ceiling owner.
   if(clear){
    int traversalRoom=startRoom,firstWall=-1,firstRoom=-1,firstNeighbor=-1;
    double firstT=-1.0,firstZ=-1.0;
    const char* reason="no_wall_hit";
    double previousT=0.0;
    for(int hop=0;hop<64 && traversalRoom>=0; ++hop){
     const auto& current=game.world.rooms[size_t(traversalRoom)];
     double closest=120.0;int edgeIndex=-1;
     for(size_t wi=0;wi<current.walls.size();++wi){
      const auto& edge=current.walls[wi];
      double t=0.0,u=0.0;
      if(sector::raySeg(game.player,{dx,dy},edge.a,edge.b,t,u) && t>previousT+1e-5 && t<closest){closest=t;edgeIndex=int(wi);}
     }
     if(edgeIndex<0){reason="no_wall_hit";break;}
     const auto& edge=current.walls[size_t(edgeIndex)];
     const sector::V at{game.player.x+dx*closest,game.player.y+dy*closest};
     const double atZ=eyeHeight+dz*closest;
     firstWall=edgeIndex;firstRoom=traversalRoom;firstNeighbor=edge.neighbor;firstT=closest;firstZ=atZ;
     if(edge.neighbor<0 || edge.neighbor>=int(game.world.rooms.size())){reason="solid_wall";break;}
     const auto& next=game.world.rooms[size_t(edge.neighbor)];
     const double low=std::max({current.floorAt(at),next.floorAt(at),edge.sill});
     const double high=std::min({current.ceil,next.ceil,edge.lintel>0?edge.lintel:1e6});
     if(!(atZ>low+1e-5 && atZ<high-1e-5)){reason="portal_height_blocked";break;}
     previousT=closest;
     traversalRoom=edge.neighbor;
     reason="portal_crossed";
    }
    std::fprintf(stderr,"ROOF_RAY_WALL_PATH: pixel_x=%d pixel_y=%d start_room=%d stop_room=%d wall=%d neighbor=%d ray_t=%.5f ray_z=%.5f reason=%s\n",px,ch-1-py,startRoom,firstRoom,firstWall,firstNeighbor,firstT,firstZ,reason);
    // v2.59.314: correlate the first blocked ray with the wall bands
    // actually eligible for submission by the normal sector wall path.
    // These are CPU-side predictions, NOT proof of GPU raster coverage.
    if(firstRoom>=0 && firstWall>=0){
     const auto& owner=game.world.rooms[size_t(firstRoom)];
     const auto& boundary=owner.walls[size_t(firstWall)];
     const sector::V crossing{game.player.x+dx*firstT,game.player.y+dy*firstT};
     const double ownerFloor=owner.floorAt(crossing);
     const bool hasNeighbor=firstNeighbor>=0 && firstNeighbor<int(game.world.rooms.size());
     const bool doorOwned=isDoorWall(size_t(firstRoom),size_t(firstWall),game.doors);
     const bool solidEnabled=sectorSolidWallsVisible && sectorArchitectureDiagnostic!=2 && !doorOwned;
     const double neighborFloor=hasNeighbor?game.world.rooms[size_t(firstNeighbor)].floorAt(crossing):ownerFloor;
     const double neighborCeiling=hasNeighbor?game.world.rooms[size_t(firstNeighbor)].ceil:owner.ceil;
     const double apertureLow=hasNeighbor?std::max({ownerFloor,neighborFloor,boundary.sill}):ownerFloor;
     const double apertureHigh=hasNeighbor?std::min({owner.ceil,neighborCeiling,boundary.lintel>0?boundary.lintel:1e6}):owner.ceil;
     const bool collapsed=hasNeighbor && apertureLow>=apertureHigh;
     const bool bottomBand=hasNeighbor && !collapsed && apertureLow>ownerFloor+1e-5;
     const bool headerOwner=hasNeighbor && !collapsed && sectorPortalHeadersVisible && firstRoom<firstNeighbor && apertureHigh<std::min(owner.ceil,neighborCeiling)-1e-5;
     const bool vaulted=hasNeighbor && (roomHasVaultCanopy(owner)||roomUsesAdaptiveVault(owner)||roomHasVaultCanopy(game.world.rooms[size_t(firstNeighbor)])||roomUsesAdaptiveVault(game.world.rooms[size_t(firstNeighbor)]));
     const double headerTop=headerOwner?(vaulted?std::clamp(std::min(vaultBoundaryElevation(owner,crossing),vaultBoundaryElevation(game.world.rooms[size_t(firstNeighbor)],crossing)),apertureHigh,std::min(owner.ceil,neighborCeiling)):std::min(owner.ceil,neighborCeiling)):apertureHigh;
     const bool expectedSolid=(!hasNeighbor || collapsed) && solidEnabled;
     const bool expectedBottom=bottomBand && firstZ>=ownerFloor-1e-4 && firstZ<=apertureLow+1e-4;
     const bool expectedHeader=headerOwner && firstZ>=apertureHigh-1e-4 && firstZ<=headerTop+1e-4;
     const bool expectedAtHeight=(expectedSolid && firstZ>=ownerFloor-1e-4 && firstZ<=owner.ceil+1e-4)||expectedBottom||expectedHeader;
     // v2.59.315: test whether an ACTUALLY submitted wallQuad covers
     // this ray crossing in world space. This uses the same wallQuad input
     // coordinates and vertical interpolation as the draw path, rather than
     // guessing coverage from room ceiling heights. It does not prove GL
     // clipping, culling, depth writes or rasterization at the sample pixel.
     const auto& submitted=wallAudit().submitted;
     int sameWallBands=0,rayBandHits=0;
     double closestHeightGap=1e9;
     for(const auto& band:submitted){
      if(band.room!=firstRoom || band.wall!=firstWall)continue;
      ++sameWallBands;
      const sector::V edgeVector=band.b-band.a;
      const double edgeLength2=sector::len2(edgeVector);
      if(edgeLength2<1e-12)continue;
      const double alpha=sector::dot(crossing-band.a,edgeVector)/edgeLength2;
      const sector::V projected=band.a+edgeVector*alpha;
      const double lateral=std::sqrt(sector::len2(crossing-projected));
      if(alpha<-.0001 || alpha>1.0001 || lateral>.025)continue;
      const double lo=band.lowA+(band.lowB-band.lowA)*alpha;
      const double hi=band.highA+(band.highB-band.highA)*alpha;
      const double heightGap=firstZ<lo?lo-firstZ:(firstZ>hi?firstZ-hi:0.0);
      closestHeightGap=std::min(closestHeightGap,heightGap);
      if(heightGap<.0001)++rayBandHits;
     }
     // v2.59.317: screen-pixel ray against the two actual wallQuad
     // triangles, with barycentric inclusion and signed facing. Unlike
     // height-band checks this tests the exact 3D triangle footprint.
     // The capture ray is reconstructed from the camera FOV/pitch;
     // this remains a CPU diagnostic, not a GL fragment readback.
     int screenTriangleHits=0,frontFacingHits=0,backFacingHits=0;
     double closestTriangleT=1e9;
     const double originX=game.player.x,originY=game.player.y,originZ=eyeHeight;
     auto triangleProbe=[&](double ax,double ay,double az,double bx,double by,double bz,double cx,double cY,double cz){
      const double e1x=bx-ax,e1y=by-ay,e1z=bz-az;
      const double e2x=cx-ax,e2y=cY-ay,e2z=cz-az;
      const double pxv=dy*e2z-dz*e2y,pyv=dz*e2x-dx*e2z,pzv=dx*e2y-dy*e2x;
      const double det=e1x*pxv+e1y*pyv+e1z*pzv;
      if(std::abs(det)<1e-10)return;
      const double invDet=1.0/det;
      const double tx=originX-ax,ty=originY-ay,tz=originZ-az;
      const double u=(tx*pxv+ty*pyv+tz*pzv)*invDet;
      if(u<-1e-6||u>1.000001)return;
      const double qx=ty*e1z-tz*e1y,qy=tz*e1x-tx*e1z,qz=tx*e1y-ty*e1x;
      const double v=(dx*qx+dy*qy+dz*qz)*invDet;
      if(v<-1e-6||u+v>1.000001)return;
      const double t=(e2x*qx+e2y*qy+e2z*qz)*invDet;
      if(t<=1e-5||t>120.0)return;
      ++screenTriangleHits;
      if(det>0)++frontFacingHits;else ++backFacingHits;
      closestTriangleT=std::min(closestTriangleT,t);
     };
     for(const auto& band:submitted){
      if(band.room!=firstRoom||band.wall!=firstWall)continue;
      triangleProbe(band.a.x,band.a.y,band.lowA,band.b.x,band.b.y,band.lowB,band.b.x,band.b.y,band.highB);
      triangleProbe(band.a.x,band.a.y,band.lowA,band.b.x,band.b.y,band.highB,band.a.x,band.a.y,band.highA);
     }
     std::fprintf(stderr,"ROOF_RAY_SCREEN_TRIANGLE: pixel_x=%d pixel_y=%d room=%d wall=%d triangles_hit=%d facing_positive=%d facing_negative=%d nearest_t=%.5f depth_clear=%d\n",px,ch-1-py,firstRoom,firstWall,screenTriangleHits,frontFacingHits,backFacingHits,closestTriangleT<1e8?closestTriangleT:-1.0,int(clear));
     std::fprintf(stderr,"ROOF_RAY_SUBMITTED_COVERAGE: pixel_x=%d pixel_y=%d room=%d wall=%d bands=%d ray_band_hits=%d nearest_height_gap=%.5f audit_enabled=%d depth_clear=%d\n",px,ch-1-py,firstRoom,firstWall,sameWallBands,rayBandHits,closestHeightGap<1e8?closestHeightGap:-1.0,int(wallAudit().enabled),int(clear));
     std::fprintf(stderr,"ROOF_RAY_WALL_SURFACE: pixel_x=%d pixel_y=%d room=%d wall=%d neighbor=%d ray_z=%.5f owner_floor=%.5f owner_ceil=%.5f neighbor_ceil=%.5f aperture_low=%.5f aperture_high=%.5f header_top=%.5f solid_enabled=%d door_owned=%d collapsed=%d bottom_submitted=%d header_submitted=%d solid_submitted=%d expected_at_ray_height=%d\n",px,ch-1-py,firstRoom,firstWall,firstNeighbor,firstZ,ownerFloor,owner.ceil,neighborCeiling,apertureLow,apertureHigh,headerTop,int(solidEnabled),int(doorOwned),int(collapsed),int(bottomBand),int(headerOwner),int(expectedSolid),int(expectedAtHeight));
    }

   }
   // v2.59.312: intersect the ray against each room's OWN horizontal
   // ceiling plane. Select the nearest valid indoor ceiling footprint;
   // the old camera-ceiling plane could misattribute lower neighboring rooms.
   double nearestT=120.0;
   int room=-1;
   for(size_t ri=0;ri<game.world.rooms.size();++ri){
    const auto& candidate=game.world.rooms[ri];
    if(candidate.outdoor || dz<=1e-6)continue;
    const double candidateT=(candidate.ceil-eyeHeight)/dz;
    if(!(candidateT>0.0 && candidateT<nearestT))continue;
    const double hitX=game.player.x+dx*candidateT;
    const double hitY=game.player.y+dy*candidateT;
    if(sector::locate(game.world,{hitX,hitY})!=int(ri))continue;
    nearestT=candidateT;
    room=int(ri);
   }
   const bool valid=room>=0;
   if(!valid)++unprojectable;
   const double wx=valid?game.player.x+dx*nearestT:game.player.x;
   const double wy=valid?game.player.y+dy*nearestT:game.player.y;
   const int kind=room>=0?game.world.rooms[size_t(room)].kind:-1;
   const int outdoor=room>=0?int(game.world.rooms[size_t(room)].outdoor):-1;
   if(clear){
    std::fprintf(stderr,"ROOF_RAY_ACTUAL_CEILING: pixel_x=%d pixel_y=%d room=%d hit=%d ray_t=%.5f ceiling=%.5f\n",px,ch-1-py,room,int(valid),valid?nearestT:-1.0,valid?game.world.rooms[size_t(room)].ceil:-1.0);
   }
   // v2.59.311: correlate each depth-clear ray with the ACTUAL sector
   // ceiling owner and the two renderer submission predicates. This audit
   // does not claim a curved-vault triangle intersection: the ray above
   // intersects candidate room ceiling planes and their room footprints.
   if(clear && room>=0){
    const auto& candidate=game.world.rooms[size_t(room)];
    const bool vaultCanopy=roomHasVaultCanopy(candidate);
    const bool adaptiveVault=roomUsesAdaptiveVault(candidate);
    const bool planarCeiling=!candidate.outdoor && !vaultCanopy && !adaptiveVault && candidate.walls.size()>=3;
    const bool roofEligible=vaultCanopy||adaptiveVault;
    const double roofDistance2=sector::len2(candidate.center-game.player);
    const bool roofDistanceCulled=roofDistance2>70.*70. && !roofEligible;
    const char* roofBranch=candidate.outdoor?"outdoor_none":roofEligible?(vaultCanopy?"rectangular_vault":"adaptive_vault"):(planarCeiling?"planar_ceiling":"no_ceiling_owner");
    // surface() submits ordinary indoor ceilings without a distance cull.
    // architecture() submits owned vaults without the 70-tile cull.
    const bool expectedSubmission=roofEligible||planarCeiling;
    std::fprintf(stderr,"ROOF_RAY_GEOMETRY: pixel_x=%d pixel_y=%d room=%d branch=%s expected_submission=%d roof_distance_culled=%d camera_ceiling=%.4f candidate_ceiling=%.4f ceiling_delta=%.4f distance2=%.3f wall_count=%zu\n",px,ch-1-py,room,roofBranch,int(expectedSubmission),int(roofDistanceCulled),ceiling,candidate.ceil,candidate.ceil-ceiling,roofDistance2,candidate.walls.size());
    const bool canopy=roomHasVaultCanopy(candidate);
    const bool adaptive=roomUsesAdaptiveVault(candidate);
    unsigned portalEdges=0,solidEdges=0;
    for(const auto& edge:candidate.walls){if(edge.neighbor>=0)++portalEdges;else ++solidEdges;}
    std::fprintf(stderr,"ROOF_ROOM_AUDIT: room=%d kind=%d outdoor=%d ceiling=%.4f floor=%.4f canopy=%d adaptive_vault=%d portal_edges=%u solid_edges=%u\n",room,kind,int(candidate.outdoor),candidate.ceil,candidate.floor,int(canopy),int(adaptive),portalEdges,solidEdges);
   }
   std::fprintf(stderr,"ROOF_RAY_SAMPLE: x=%d y=%d depth_clear=%d valid=%d world_x=%.3f world_y=%.3f room=%d kind=%d outdoor=%d\n",px,ch-1-py,int(clear),int(valid),wx,wy,room,kind,outdoor);
  }
  std::fprintf(stderr,"ROOF_RAY_SUMMARY: clear=%u covered=%u unprojectable=%u samples=72\n",missing,covered,unprojectable);
 }
 // The stencil buffer records the LAST depth-passing primitive class.
 // Read after scene rendering; HUD never writes stencil because depth is disabled.
 // Pixel colors: floor green, ceiling cyan, wall red, decoration yellow,
 // vault magenta, unscoped blue, actor sprites orange, uncovered black.
 // No source image is modified.
 if(surfaceOwnerProbe()){
  GLint bits=0;glGetIntegerv(GL_STENCIL_BITS,&bits);
  if(bits<4){std::fprintf(stderr,"SURFACE_OWNER_PROBE_ERROR: stencil buffer unavailable (%d bits)\n",bits);running=false;}
  else{
   std::vector<unsigned char> owners(size_t(cw)*ch,0);
   glReadPixels(0,0,cw,ch,GL_STENCIL_INDEX,GL_UNSIGNED_BYTE,owners.data());
   const unsigned char palette[9][3]={{0,0,0},{45,210,70},{25,220,245},{245,55,45},{255,210,20},{225,40,240},{50,90,235},{255,140,35},{160,120,80}};
   unsigned counts[9]={};
   for(size_t i=0;i<owners.size();++i){const unsigned k=std::min(unsigned(owners[i]),8u);++counts[k];
    pixels[i*4+0]=palette[k][0];pixels[i*4+1]=palette[k][1];pixels[i*4+2]=palette[k][2];pixels[i*4+3]=255;}
   std::fprintf(stderr,"SURFACE_OWNER_PROBE: stencil_bits=%d floor=%u ceiling=%u wall=%u decoration=%u vault=%u unscoped=%u uncovered=%u actor_sprite=%u door_leaf=%u\n",bits,counts[1],counts[2],counts[3],counts[4],counts[5],counts[6],counts[0],counts[7],counts[8]);
  }
 }
 for(int y=0;y<ch/2;++y)for(int x=0;x<pitch;++x)
  std::swap(pixels[size_t(y)*pitch+x],pixels[size_t(ch-1-y)*pitch+x]);
 SDL_Surface* captureSurface=SDL_CreateSurfaceFrom(cw,ch,SDL_PIXELFORMAT_RGBA32,pixels.data(),pitch);
 if(!captureSurface){std::fprintf(stderr,"CAPTURE_FAIL: SDL_CreateSurfaceFrom: %s\n",SDL_GetError());running=false;}
 else {
  SDL_Surface* bmpSurface=SDL_ConvertSurface(captureSurface,SDL_PIXELFORMAT_RGB24);
  if(!bmpSurface)std::fprintf(stderr,"CAPTURE_FAIL: RGB24 conversion: %s\n",SDL_GetError());
  else {
   if(!SDL_SaveBMP(bmpSurface,capturePath.c_str()))std::fprintf(stderr,"CAPTURE_FAIL: SDL_SaveBMP: %s\n",SDL_GetError());
   else std::fprintf(stderr,"CAPTURE_OK: %s\n",capturePath.c_str());
   SDL_DestroySurface(bmpSurface);
  }
  SDL_DestroySurface(captureSurface);running=false;
 }
}
if(fpsBenchmark){
 fpsSubmissions+=frameRenderCounters.submissions;
 fpsMaxSubmissions=std::max(fpsMaxSubmissions,frameRenderCounters.submissions);
 fpsPrimitives+=frameRenderCounters.architecturalPrimitives;
 fpsMaxPrimitives=std::max(fpsMaxPrimitives,frameRenderCounters.architecturalPrimitives);
 fpsSwapBegin=SDL_GetPerformanceCounter();
 const double renderMs=1000.*double(fpsSwapBegin-fpsDrawBegin)/fpsCounterHz;
 fpsRenderTotalMs+=renderMs;fpsRenderMaxMs=std::max(fpsRenderMaxMs,renderMs);
}
SDL_GL_SwapWindow(win);
if(fpsBenchmark){
 const Uint64 swapDone=SDL_GetPerformanceCounter();
 fpsSwapTotalMs+=1000.*double(swapDone-fpsSwapBegin)/fpsCounterHz;
 const double frameMs=1000.*double(swapDone-fpsPrevious)/fpsCounterHz;
 benchmarkTimes.add(frameMs);
 fpsTotalMs+=frameMs;fpsMaxMs=std::max(fpsMaxMs,frameMs);
 if(frameMs>33.333)++fpsSlow33;if(frameMs>50.)++fpsSlow50;
 ++fpsFrames;
 if(double(swapDone-fpsWindowStart)/fpsCounterHz>=5.)flushFpsSample(swapDone);
}
}
if(fpsBenchmark)flushFpsSample(SDL_GetPerformanceCounter());
if(fpsBenchmark)benchmarkTimes.report(stderr);
GLuint ids[]={art.cathedralFloor,art.cathedralFloorAlt,art.basalt,art.metal,art.wall,art.floor,art.ceiling,art.enemy,art.health,art.ammo,art.weapon,art.heavy,art.runner,art.weapon2,art.wallAlt,art.floorAlt,art.ceilingAlt,art.barrel,art.key,art.switchPanel,art.cache,art.prop,art.enemyBack,art.enemySide,art.enemyWalk,art.enemyAttack,art.ornament,art.spire,art.crystal,art.arch};glDeleteTextures(30,ids);sound.close();wallBuffers.releaseAll();SDL_GL_DestroyContext(ctx);SDL_DestroyWindow(win);SDL_Quit();return 0;}