#pragma once
// v0.44: deterministic, distance-attenuated point lights evaluated on CPU.
// No GPU shaders or shadow maps required; no mutable RNG and no frame flicker.
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace ProceduralLighting {
struct RGB {float r,g,b;};
inline unsigned hash(int x,int y,unsigned seed){
 unsigned v=unsigned(x)*73856093u ^ unsigned(y)*19349663u ^ seed*83492791u;
 v^=v>>16;v*=0x7feb352du;v^=v>>15;v*=0x846ca68bu;v^=v>>16;return v;
}
inline RGB sample(float x,float y,unsigned palette){
 // Fixtures are shared by adjacent tiles; samples never depend on camera position.
 constexpr int cell=7;
 const int cx=int(std::floor(x/float(cell))),cy=int(std::floor(y/float(cell)));
 RGB out{.61f,.64f,.72f};
 for(int j=-1;j<=1;++j)for(int i=-1;i<=1;++i){
  const int gx=cx+i,gy=cy+j;
  const unsigned h=hash(gx,gy,palette);
  const float px=(gx+.5f)*cell,py=(gy+.5f)*cell;
  const float dx=x-px,dy=y-py;
  const float radius=4.0f+float((h>>5)&3u);
  const float d2=dx*dx+dy*dy;
  const float falloff=std::max(0.f,1.f-d2/(radius*radius));
  const float power=.70f*falloff*falloff;
  switch(h%4u){
   case 0:out.r+=1.42f*power;out.g+=.57f*power;out.b+=.20f*power;break;
   case 1:out.r+=.21f*power;out.g+=.66f*power;out.b+=1.46f*power;break;
   case 2:out.r+=.20f*power;out.g+=.60f*power;out.b+=1.35f*power;break;
   default:out.r+=.27f*power;out.g+=.55f*power;out.b+=1.32f*power;break;
  }
 }
 return {std::min(out.r,1.8f),std::min(out.g,1.8f),std::min(out.b,1.8f)};
}
inline float faceShade(int face){
 // Approximate directional light: top=1, east=.85, south=.72, west=.63.
 constexpr float shades[]={1.f,.85f,.72f,.63f};
 return shades[(face%4+4)%4];
}
}
