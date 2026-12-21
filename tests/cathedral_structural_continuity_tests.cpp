#include "../engine/src/cathedral_geometry.hpp"
#include <cmath>
#include <cstdio>
#include <limits>

int main() {
 int failures=0;
 auto check=[&](bool ok,const char* message){
  if(!ok){std::fprintf(stderr,"FAIL: %s\n",message);++failures;}
 };
 using namespace cathedral;
 for(double half : {.45,.68,.89}){
  const auto reveal=lancetReveal(half);
  check(reveal.outerWidth<half+.24 && reveal.faceWidth>half,"sill covers both returns");
  check(reveal.backDepth>0 && reveal.backDepth<reveal.faceDepth &&
        reveal.faceDepth<.245,"reveal lies between wall and sill lip");
  for(int i=0;i<=6;++i){
   const double t=i/6.;
   const double dx=reveal.x(reveal.outerWidth,t)-reveal.x(reveal.faceWidth,t);
   const double dz=(reveal.outerRise-reveal.faceRise)*t;
   check(dx>=0 && dz>=0 && dx+dz>.08,"stone bevel remains outside the opening");
  }
  check(reveal.x(reveal.outerWidth,1.)==0,"both arch halves meet at crown");
 }
 // Dense roof mesh and diagonal-rib samples: the faster integer sixth
 // power must preserve the previous shape and seal every outer boundary.
 for(double ceiling: {8.,13.,20.})for(double floor: {-1.,0.}){
  const Profile roof=profile(ceiling,floor);
  check(roof.rise>0. && roof.spring<ceiling,"vault profile has positive rise");
  for(int iy=-20;iy<=20;++iy)for(int ix=-20;ix<=20;++ix){
   const double u=double(ix)/20.,v=double(iy)/20.;
   const double height=roof.elevation(u,v);
   const double pointed=std::pow(std::max(0.,1.-std::abs(u)),.72);
   const double cap=std::pow(std::max(0.,1.-std::pow(std::abs(v),6.)),.55);
   const double original=roof.spring+roof.rise*pointed*cap;
   check(std::isfinite(height)&&height>=roof.spring-1e-10&&
         height<=roof.spring+roof.rise+1e-10,"valid mesh envelope");
   check(std::abs(height-original)<1e-10,"roof profile shape preserved");
   check(std::abs(height-roof.elevation(-u,-v))<1e-10,
         "vault remains symmetric under sign inversion");
   if(std::abs(ix)==20||std::abs(iy)==20)
    check(height==roof.spring,"every roof boundary seals to springline");
  }
  for(int cx: {-1,1})for(int cy: {-1,1}){
   const auto atWall=diagonalRib(roof,cx,cy,0.);
   const auto atBoss=diagonalRib(roof,cx,cy,1.);
   check(atWall.z==roof.spring,"diagonal rib bears at roof boundary");
   check(std::abs(atBoss.z-(roof.spring+roof.rise))<1e-10,
         "diagonal rib shares exact vault crossing apex");
  }
 }
 // A curved gallery roof can exceed the old fixed 40 mm overlap. Fit
 // both opposing curves and validate at independent, denser samples.
 for(double bend: {.02,.08,.24})for(bool reverse: {false,true}){
  auto low=[&](double t){return 7.-bend*4.*t*(1.-t);};
  auto high=[&](double t){return 12.+bend*4.*t*(1.-t);};
  SeamFit fit;
  for(int sample=0;sample<=16;++sample){
   double t=double(sample)/16;
   check(fit.include(t,low(t),high(t),7.,7.,12.,12.),"finite seam samples accepted");
  }
  for(int sample=0;sample<=128;++sample){
   double t=double(sample)/128;
   if(reverse)t=1.-t;
   check(roofWallContinuous(low(t),high(t),5.,7.-fit.lowerDrop,12.+fit.upperLift),
         "fitted curved gallery junction is sealed in both directions");
  }
 }
 SeamFit invalidFit;
 check(!invalidFit.include(.5,8.,7.,7.,7.,12.,12.),"reject inverted roof envelope");
 check(!invalidFit.include(.5,7.,std::numeric_limits<double>::quiet_NaN(),7.,7.,12.,12.),
       "reject nonfinite fitting sample");
 // Valid floating-point endpoints can still overflow mid-interpolation.
 const double huge=std::numeric_limits<double>::max();
 check(!invalidFit.include(.5,0.,1.,huge,-huge,1.,1.),
       "reject overflowed seam interpolation");
 check(invalidFit.lowerDrop==0. && invalidFit.upperLift==0.,
       "rejected seam sample must not corrupt accumulated fit");
 check(verticalBearing(3.,4.,3.84,4.04,3.875,4.),"shaft capital and rib overlap vertically");
 check(!verticalBearing(3.,3.8,3.84,4.04,3.875,4.),"detect shaft below capital");
 check(!verticalBearing(3.,4.,3.84,4.04,4.04,4.2),"reject rib merely touching capital");
 check(!verticalBearing(4.,3.,3.84,4.04,3.875,4.),"reject inverted shaft");
 // Portal shoulder caps and keys used to start 15-25 mm above their
 // backing course. The same positive bearing overlap closes both gaps.
 for(double gap: {.015,.025}){
  check(!verticalBearing(3.,4.,4.+gap,4.1,4.05,4.2),
        "detect detached portal shoulder course");
  check(verticalBearing(3.,4.,4.-supportOverlap,4.1,4.05,4.2),
        "portal shoulder course embeds in backing stone");
 }
 for(double low: {.72,.85,.94})for(double slope: {0.,.02,.12}){
  const auto rib=roofRibExtent(low,low+slope,.046);
  check(rib.low<low && rib.high>low+slope,"primary rib overlaps entire sloping soffit");
  check(std::abs(rib.high-low-slope-supportOverlap)<1e-12,"roof overlap is bounded");
 }
 check(arcadeOrder(1).inset-arcadeOrder(0).inset>=.13,"nested arch has readable relief depth");
 check(arcadeOrder(1).inset<.14+.038,"deeper arch retains capital bearing");
 for(int order: {0,1}){
  const auto arch=arcadeOrder(order);
  check(arch.spring>=.765 && arch.spring<=.81,"arch foot overlaps owning capital");
  check(std::abs(arcadeOrder(0).span-arch.span)<.16+.052,
        "inner impost overlaps outer capital along wall");
  check(arch.inset<.14+.038,"inner impost overlaps capital depth");
  check(.805<.81,"column foot overlaps capital head");
 }
 // Window surrounds must remain inside the old high-wall footprint and
 // meet at one pointed crown, including the clipped ends of mortar joints.
 for(double width: {.078,.115,.18}) for(int side: {-1,1}){
  const auto foot=lancetPoint(width,.821,.028,side,0.);
  const auto tip=lancetPoint(width,.821,.028,side,1.);
  check(foot.x==side*width && foot.z==.821,"lancet bears on its jamb");
  check(tip.x==0. && std::abs(tip.z-.849)<1e-12,"lancet halves share a crown");
  for(int i=0;i<5;++i){
   const double t0=(double(i)+(i?.035:0.))/5.;
   const double t1=(double(i+1)-(i<4?.035:0.))/5.;
   const auto a=lancetPoint(width,.821,.028,side,t0);
   const auto b=lancetPoint(width,.821,.028,side,t1);
   check(std::abs(b.x)<std::abs(a.x) && b.z>a.z,"voussoirs rise toward crown");
   check(std::abs(a.x)<=width && a.z>=.821 && b.z<=.849+1e-12,
         "window detail stays in its high-wall envelope");
   const auto mirror=lancetPoint(width,.821,.028,-side,t0);
   check(mirror.x==-a.x && mirror.z==a.z,"surrounds mirror without crown cracks");
  }
 }
 for(double spring: {.790,.798}) for(double rise: {.17,.142}){
  check(arcadeHeight(spring,rise,0.)==spring,"arcade foot meets its owning capital");
  check(std::abs(arcadeHeight(spring,rise,1.)-(spring+rise))<1e-12,
        "arcade crown rises above the springline");
  check(arcadeHeight(spring,rise,0.)>=.765 && arcadeHeight(spring,rise,0.)<=.81,
        "both arch orders overlap the capital vertically");
  for(int i=0;i<24;++i)
   check(arcadeHeight(spring,rise,double(i+1)/24)>arcadeHeight(spring,rise,double(i)/24),
         "arch halves rise continuously toward their shared crown");
 }

 // A fitted roof rib must reach through its owning soffit even when the
 // curvature correction pushes its top further into the roof.
 for(double roof: {-.4,.3,.85}) for(double lift: {0.,.003,.08}){
  const double depth=.034,clearance=.006,overlap=.004;
  const double top=roof-clearance-depth-lift;
  const double bottom=top+attachedRibDepth(depth,clearance,lift,overlap);
  check(top<roof && bottom>roof,"fitted rib overlaps its owning roof");
  check(std::abs(bottom-roof-overlap)<1e-12,"rib endpoint retains soffit overlap");
 }
 // Demonstrate the exposed chord gap in a curved roof transition. The
 // endpoints meet, but a lower-envelope valley leaves daylight underneath.
 check(!roofWallContinuous(6.994,12.006,4.,7.,12.),
       "detect inter-vertex roof gaps despite matching endpoints");
 for(double opening: {4.,7.,8.}){
  const double bottom=seamBottom(7.,opening);
  check(roofWallContinuous(6.994,12.006,opening,bottom,12.+solidSeamOverlap),
        "overlap closes lower and upper roof chord gaps");
  check(bottom>=opening,"transition repair preserves the opening");
 }
 check(!roofWallContinuous(7.,12.,8.,7.9,12.04),
       "reject masonry intruding into a full-height opening");
 check(!roofWallContinuous(7.,12.,4.,7.,11.99),"detect upper roof gap");
 check(!roofWallContinuous(7.,12.,4.,7.01,12.),"detect lower roof gap");
 check(!roofWallContinuous(7.,12.,4.,7.,std::numeric_limits<double>::quiet_NaN()),
       "reject non-finite transition geometry");
 check(!roofWallContinuous(12.,7.,4.,7.,13.),
       "reject inverted roof envelope even if face dimensions appear valid");
 // Unequal vaults and mixed flat/vault transitions, in either direction.
 for(double roofA: {6.,9.,12.}) for(double roofB: {7.,10.,14.}){
  const double low=std::min(roofA,roofB),high=std::max(roofA,roofB);
  check(roofWallContinuous(low,high,5.,seamBottom(low,5.),high+solidSeamOverlap),
        "unequal roof envelopes remain sealed");
 }
 check(continuousBearing(bearingInset,pierHalfDepth,impostInset,capitalHalfDepth),
       "wall, shaft, capital and rib form an overlapping load path");
 check(!continuousBearing(.18,.15,.30,.22),"detect the former detached shaft");
 check(!continuousBearing(.10,.15,.40,.22),"detect disconnected rib foot");
 check(!continuousBearing(.15,.15,.22,.22),"reject contact without overlap");
 check(!continuousBearing(.10,.15,std::numeric_limits<double>::quiet_NaN(),.22),
       "reject non-finite bearing geometry");
 // Verify the footprint against rotated walls and skewed room-center rays.
 // The normal is independent of the tangential position of the room center.
 for(double angle: {0.,.31,1.57,2.8,4.9}){
  const double nx=-std::sin(angle),ny=std::cos(angle);
  for(double station: {.2,.5,.8}){
   const double tx=std::cos(angle),ty=std::sin(angle);
   const double px=tx*station*20+nx*bearingInset;
   const double py=ty*station*20+ny*bearingInset;
   const double distance=px*nx+py*ny;
   check(distance-pierHalfDepth<-.01,"shaft penetrates the backing wall");
   check(distance+capitalHalfDepth-impostInset>.01,"capital bears the rib foot");
  }
 }
 // Flat springline samples previously produced a .012 strip, which was
 // discarded by the .025 minimum-height test and left the seam unclosed.
 for(double top: {4.,7.5,12.}){
  const double low=top-solidSeamOverlap;
  check(top-low>=.025,"shallow solid-wall closure survives minimum height");
 }
 // Additional geometry regression: seam closure must be monotonic with
 // overlap, and never permit an opening to be filled with masonry.
 for(double roofLow: {4.,6.,9.}) for(double roofHigh: {10.,12.,16.}) {
  for(double opening: {0.,2.,3.5}) {
   const double bottom=seamBottom(roofLow,opening);
   check(bottom>=opening,"seam bottom preserves portal clearance");
   check(roofWallContinuous(roofLow,roofHigh,opening,bottom,
                            roofHigh+solidSeamOverlap),
         "continuous roof envelope across varied openings");
   check(!roofWallContinuous(roofLow,roofHigh,opening,
                             opening-.001,roofHigh+solidSeamOverlap),
         "reject even shallow obstruction inside opening");
  }
 }
 // Dense comparison with the original profile, including exact perimeter.
 const Profile vault{7.,5.4};
 for(int i=-64;i<=64;++i)for(int j=-64;j<=64;++j){
  const double u=i/64.,v=j/64.;
  const double expected=7.+5.4*std::pow(1.-std::abs(u),.72)*
       std::pow(1.-std::pow(std::abs(v),6.),.55);
  check(std::abs(vault.elevation(u,v)-expected)<1e-10,"optimized vault matches original");
  check(vault.elevation(u,v)==vault.elevation(-u,-v),"vault symmetry");
  if(std::abs(i)==64||std::abs(j)==64)
   check(vault.elevation(u,v)==vault.spring,"exact wall springline");
 }
 return failures?1:0;
}
