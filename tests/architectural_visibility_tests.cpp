#include "architectural_visibility.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <initializer_list>
#include <limits>

int main() {
 const double tanV=std::tan(75.0*3.141592653589793/360.0);
 for(double aspect : {0.6, 1.0, 16.0/9.0, 3.0}) {
  ArchitecturalDetailView flat(tanV,aspect,0.0);
  assert(flat.potentiallyVisible(-8,0,64));
  assert(flat.potentiallyVisible(0,8,64));
  assert(!flat.potentiallyVisible(-20,0,400));
  assert(!flat.potentiallyVisible(0,20,400));
  assert(flat.potentiallyVisible(20,0,400));
  // All sampled 3D frustum corners must survive, including overhead detail.
  for(double pitch : {-1.5,-1.0,-0.5,0.0,0.5,1.0,1.5}) {
   ArchitecturalDetailView view(tanV,aspect,pitch);
   for(double depth : {1.0,10.0,36.0})
    for(double sx : {-1.0,0.0,1.0})
     for(double sy : {-1.0,0.0,1.0}) {
      const double forward=depth*std::cos(pitch)-sy*depth*tanV*std::sin(pitch);
      const double lateral=sx*depth*tanV*aspect;
      assert(view.potentiallyVisible(forward,lateral,forward*forward+lateral*lateral));
     }
  }
 }
 ArchitecturalDetailView overhead(tanV,1.0,1.5);
 assert(overhead.potentiallyVisible(-30,20,1300));
 // Exercise the exact policy called by the renderer, with inclusive horizons.
 ArchitecturalDetailView view(tanV,16.0/9.0,0.0);
 for(auto ornament : {CathedralOrnament::WallEtching, CathedralOrnament::WallRelief,
                      CathedralOrnament::SecondaryFacade, CathedralOrnament::RoofFascia}) {
  const double radius=cathedralOrnamentRadius(ornament);
  const double boundary=radius*radius;
  assert(view.ornamentVisible(ornament,radius,0,std::nextafter(boundary,0.0)));
  assert(view.ornamentVisible(ornament,radius,0,boundary));
  assert(!view.ornamentVisible(ornament,radius,0,std::nextafter(boundary,INFINITY)));
  assert(!view.ornamentVisible(ornament,-radius,0,boundary));
  assert(view.ornamentVisible(ornament,-8,0,64));
  assert(view.ornamentVisible(ornament,-100,0,10000,true));
  // Looking overhead disables directional rejection, but never distance LOD.
  assert(overhead.ornamentVisible(ornament,-radius,0,boundary));
  assert(!overhead.ornamentVisible(ornament,100,0,10000));
  assert(!view.ornamentVisible(ornament,0,0,-1));
  assert(!view.ornamentVisible(ornament,0,0,std::numeric_limits<double>::quiet_NaN()));
 }
 // Lock the independent detail tiers to world units, not merely to themselves.
 assert(cathedralOrnamentRadius(CathedralOrnament::RoofFascia)==20);
 assert(cathedralOrnamentRadius(CathedralOrnament::WallEtching)==24);
 assert(cathedralOrnamentRadius(CathedralOrnament::WallRelief)==24);
 assert(cathedralOrnamentRadius(CathedralOrnament::SecondaryFacade)==32);
 // Face eligibility is independent of yaw/pitch: use camera position along
 // each outward normal. Preserve the complete near field while turning.
 for(double signedDistance : {-20.0,-1.0,-.05,0.0,1.0,20.0}) {
  assert(view.etchingFaceVisible(signedDistance,64));
  assert(view.etchingFaceVisible(signedDistance,576,true));
 }
 assert(!view.etchingFaceVisible(-1,std::nextafter(64.0,INFINITY)));
 assert(view.etchingFaceVisible(-.05,576));
 assert(!view.etchingFaceVisible(std::nextafter(-.05,-INFINITY),576));
 assert(view.etchingFaceVisible(1,576));
 assert(!view.etchingFaceVisible(1,-1));
 assert(!view.etchingFaceVisible(1,std::numeric_limits<double>::quiet_NaN()));
 // Close camera views must retain facade detail at every compass heading,
 // including just behind the eye where camera motion can expose it.
 for(double forward : {-7.0,-1.0,0.0,1.0,7.0})
  for(double lateral : {-3.0,0.0,3.0}) {
   const double distance2=forward*forward+lateral*lateral;
   assert(view.potentiallyVisible(forward,lateral,distance2));
   assert(view.ornamentVisible(CathedralOrnament::WallRelief,
                               forward,lateral,distance2));
  }
 // Invalid camera geometry must not incorrectly enable extra detail.
 const double qnan=std::numeric_limits<double>::quiet_NaN();
 const double pinf=std::numeric_limits<double>::infinity();
 for(double invalid : {qnan,pinf,-pinf}) {
  assert(!view.potentiallyVisible(invalid,0,100));
  assert(!view.potentiallyVisible(0,invalid,100));
  assert(!view.potentiallyVisible(0,0,invalid));
  assert(!overhead.potentiallyVisible(0,0,invalid));
  assert(!view.etchingFaceVisible(invalid,400));
  assert(!view.etchingFaceVisible(1,invalid));
 }
 assert(!view.potentiallyVisible(0,0,-1));
 assert(view.etchingFaceVisible(qnan,400,true));
 assert(view.ornamentVisible(CathedralOrnament::WallRelief,qnan,0,qnan,true));
 // Invalid camera parameters preserve near detail but never admit distant
 // ornament through the overhead shortcut. Diagnostics remain independent.
 for(double invalid : {qnan,pinf,-pinf,0.0,-1.0}) {
  for(const auto bad : {ArchitecturalDetailView(invalid,1.0,1.5),
                        ArchitecturalDetailView(tanV,invalid,1.5)}) {
   assert(!bad.validProjection);
   assert(bad.potentiallyVisible(-4,0,16));
   assert(!bad.potentiallyVisible(12,0,144));
   assert(bad.ornamentVisible(CathedralOrnament::WallRelief,12,0,144,true));
  }
 }
 for(double invalid : {qnan,pinf,-pinf}) {
  ArchitecturalDetailView bad(tanV,1.0,invalid);
  assert(!bad.validProjection);
  assert(!bad.potentiallyVisible(12,0,144));
 }
 ArchitecturalDetailView overflow(std::numeric_limits<double>::max(),2.0,0.0);
 assert(!overflow.validProjection);
 assert(!overflow.potentiallyVisible(12,0,144));
 assert(view.validProjection && overhead.validProjection);
 // Four outward normals for a tile [10,11] x [20,21]. A distant
 // camera west/east/north/south must retain precisely its facing side.
 for(int side=0;side<4;++side) {
  const double px=side==0?-10:side==1?31:10.5;
  const double py=side==2?0:side==3?41:20.5;
  const double normals[]={10-px,px-11,20-py,py-21};
  for(int face=0;face<4;++face)
   assert(view.etchingFaceVisible(normals[face],400)==(side==face));
 }
}
