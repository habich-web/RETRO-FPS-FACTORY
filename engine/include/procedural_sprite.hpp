#pragma once
#include <array>
#include <vector>
#include <cstdint>
#include <cmath>
#include <algorithm>
namespace procedural_art {
inline uint32_t mix(uint32_t x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);}
// Seed, sprite identity and palette all influence the pixels; same inputs reproduce exactly.
inline std::vector<unsigned char> sprite(int style,uint32_t seed,std::array<int,3> palette,int w=64,int h=64){
 std::vector<unsigned char> out(size_t(w)*h*4,0);if(w<=0||h<=0)return {};
 uint32_t identity=mix(seed^uint32_t(style)*0x9e3779b9u);
 int category=style>=22?(style==22?6:style-22):(style==4||style==5||style==14||style==15||style==16)?4:(style==13||style==17)?5:0;
 int archetype=int((identity>>8)%4), hue=int(identity%45);
 // v0.25: first-person weapons are a dedicated, wide silhouette rather than enemy sprites.
 if(style==6||style==9){
  const bool heavy=style==9; const int variant=int((identity>>17)%4);
  for(int y=0;y<h;++y)for(int x=0;x<w;++x){
   double u=(x+.5)/w*2-1,v=(y+.5)/h;double a=std::abs(u);
   double barrel=heavy?.24:.16;
   bool muzzle=v>.065&&v<.22&&a<barrel*.84;
   bool rails=v>.18&&v<.67&&a<barrel+(.13+.025*variant)*(v-.18)/.49;
   bool housing=v>.43&&v<.86&&a<(.31+.14*(v-.43));
   bool grip=v>.77&&a<.28;
   bool fins=v>.46&&v<.72&&a>.31&&a<.40+(heavy?.13:.06);
   if(!(muzzle||rails||housing||grip||fins))continue;
   bool glow=(a<.085&&v>.23&&v<.75)||(v>.50&&v<.56&&a<.34);
   bool rim=a>.30&&v>.43;bool seam=(x%11<2)||(y%15<2);
   int noise=int(mix(identity^uint32_t(x/3)*9137u^uint32_t(y/3)*191u)%23)-11;
   int light=int((1-v)*38)-int(a*42)+noise;
   int r=62+light,g=78+light,b=96+light;
   if(fins){r=88+light;g=100+light;b=116+light;}
   if(rim){r-=25;g-=25;b-=23;}
   if(seam){r+=17;g+=21;b+=24;}
   if(glow){r=heavy?255:42;g=heavy?158:190;b=heavy?65:255;}
   size_t i=(size_t(y)*w+x)*4;out[i]=uint8_t(std::clamp(r,0,255));out[i+1]=uint8_t(std::clamp(g,0,255));out[i+2]=uint8_t(std::clamp(b,0,255));out[i+3]=255;
  }return out;
 }
 for(int y=0;y<h;++y)for(int x=0;x<w;++x){
  double nx=(2.*x+1-w)/w,ny=(2.*y+1-h)/h,ax=std::abs(nx),ay=std::abs(ny);
  uint32_t grain=mix(identity^uint32_t(x/3)*0x85ebca6bu^uint32_t(y/3)*0xc2b2ae35u);
  bool visible=false,glow=false,metal=false,edge=false;
  if(category==0){ // Enemies: helmet, torso, articulated arms, distinct legs, shoulder armour.
   double head=std::pow(nx/.28,2)+std::pow((ny+.55)/.29,2);
   bool helmet=head<1.0;
   bool torso=ny>-.37&&ny<.37&&ax<(.43-.10*std::abs(ny));
   bool arm=ny>-.30&&ny<.36&&ax>.36&&ax<(.59+(archetype%2)*.055);
   bool legs=ny>=.34&&ny<.91&&((nx>-.34&&nx<-.07)||(nx>.07&&nx<.34));
   visible=helmet||torso||arm||legs;
   glow=helmet&&ny<-.50&&ay<.8&&ax<.24&&((x/5+y/6+archetype)%3!=0);
   bool visor=helmet&&ny>-.65&&ny<-.47&&ax<.22;
   bool chestPlate=torso&&ny>-.20&&ny<.16&&ax<.28;
   bool kneeGuard=legs&&ny>.53&&ny<.65;
   glow=glow||visor;
   metal=arm||legs||chestPlate||kneeGuard||((x+y+archetype*7)%17<4);
   if(style==18||style==19||style==20||style==21){visible=visible&&(style==19?nx<.45:style==18?nx>-.50:true);}
   edge=(torso&&ax>.33)||(helmet&&head>.68);
  }else if(category==4){ // Pickups: distinct silhouette for medkits, ammo, keys, caches and panels.
   int kind=style==4?0:style==5?1:style==14?2:style==15?3:4;
   if(kind==0){visible=ax<.57&&ay<.58;glow=(ax<.13&&ay<.43)||(ay<.13&&ax<.43);}
   if(kind==1){visible=ax<.55&&ny>-.50&&ny<.73;metal=(x/7)%2==0;glow=ay<.25&&ax<.38;}
   if(kind==2){visible=(std::pow(nx/.50,2)+std::pow((ny+.36)/.39,2)<1)||(ay<.18&&ax<.68)||(nx>.24&&nx<.43&&ny<.67&&ny>-.12);glow=ny<-.22&&ax<.22;}
   if(kind==3){visible=ax<.65&&ay<.72;glow=(x/9+y/9)%2==0&&ax<.48&&ay<.5;}
   if(kind==4){visible=ax<.70&&ay<.65;glow=(x/11+y/7)%3==0;}
   edge=ax>.46||ay>.51;
  }else if(category==5){ // Barrels and industrial props.
   visible=ax<(.48+.08*std::cos(ny*3.))&&ay<.82;
   metal=(y%18<4)||(ax>.39);glow=(style==13&&ay<.20&&ax<.33);
   edge=ax>.43;
  }else if(category==1){ // Spires: layered, tapered crystalline needle with segmented ribs.
   double radius=.09+.55*std::clamp((ny+.92)/1.8,0.,1.);
   visible=ny>-.94&&ny<.92&&ax<radius;
   metal=(x%11<3)||((y+int(identity%17))%19<4);
   glow=ax<radius*.23&&y%13<7;
   edge=ax>radius*.80;
  }else if(category==2){ // Crystalline clusters with multiple facets.
   double f=std::min(std::abs(nx+.37)*1.4+std::abs(ny+.04)*.72,std::abs(nx-.35)*1.4+std::abs(ny+.14)*.70);
   visible=(f<.63&&ny>-.86&&ny<.85)||(ax<.23&&ay<.92);
   glow=(x+y+int(identity%13))%15<4;edge=f>.48;
  }else if(category==3){ // Monumental open arch silhouette.
   visible=(ax<.87&&ay<.87)&&!(ax<(.41+.06*archetype)&&ny>-.38&&ny<.87);
   metal=(y%14<3)||(x%13<3);edge=ax>.73;
  }else{ // Complex ornament machinery: cog-like radial hub and panel fins.
   double radial=std::sqrt(nx*nx+ny*ny);
   visible=(radial<.71&&radial>.22)||(ax<.72&&ay<.18)||(ax<.18&&ay<.72);
   glow=radial<.35;metal=((x/7+y/7)%2==0);edge=radial>.60;
  }
  if(!visible)continue;
  int shade=int(grain%31)-15;int light=(nx<0?23:-16)+(ny<0?17:-9)+shade;
  int r=palette[0]+hue/2+light,g=palette[1]+hue/3+light,b=palette[2]+hue+light;
  if(category==0){r=95+hue+light;g=70+int((identity>>12)%75)+light;b=92+int((identity>>20)%90)+light;}
  if(category==4){r=145+light;g=125+light;b=65+light;}
  if(metal){r+=22;g+=27;b+=35;}if(edge){r-=38;g-=38;b-=34;}
  if(glow){r=category==4?70:55;g=category==4?245:185;b=category==4?155:255;}
  size_t i=(size_t(y)*w+x)*4;out[i]=uint8_t(std::clamp(r,0,255));out[i+1]=uint8_t(std::clamp(g,0,255));out[i+2]=uint8_t(std::clamp(b,0,255));out[i+3]=255;
 }
 return out;
}
}
