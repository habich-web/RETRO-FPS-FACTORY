#pragma once
#include <cmath>

// Tile-center horizontal distances in world units. These limits apply only
// to repeated ornament, never to walls, roof backing or structural silhouettes.
enum class CathedralOrnament { WallEtching, WallRelief, SecondaryFacade, RoofFascia };

constexpr double cathedralOrnamentRadius(CathedralOrnament ornament) {
 switch(ornament) {
 case CathedralOrnament::RoofFascia: return 20.0;
 case CathedralOrnament::SecondaryFacade: return 32.0;
 default: return 24.0;
 }
}

// Horizontal projection of the camera frustum, with no vertical rejection.
// This deliberately admits overhead detail at any height. Near the zenith or
// nadir that projection covers every direction, so directional culling stops.
struct ArchitecturalDetailView {
 static constexpr double nearDetailRadiusSquared=8.0*8.0;
 double denominator=0.0;
 double sideScale=0.0;
 double planeGuard=0.0;
 bool validProjection=false;

 ArchitecturalDetailView(double tanHalfVerticalFov, double aspect, double pitch) {
  if(!std::isfinite(tanHalfVerticalFov) || tanHalfVerticalFov<=0.0 ||
     !std::isfinite(aspect) || aspect<=0.0 || !std::isfinite(pitch))return;
  const double c=std::cos(pitch), s=std::sin(pitch);
  // The top/bottom corner nearest the horizontal plane has the smallest
  // horizontal forward component. Use that corner, not a circular cone:
  // the actual OpenGL frustum has a rectangular cross section.
  denominator=c-tanHalfVerticalFov*std::abs(s);
  sideScale=tanHalfVerticalFov*aspect;
  planeGuard=2.0*std::hypot(denominator,sideScale);
  validProjection=std::isfinite(denominator) && std::isfinite(sideScale) &&
                  sideScale>0.0 && std::isfinite(planeGuard);
 }

 bool potentiallyVisible(double forward, double lateral, double distanceSquared) const {
  // Invalid projections must never force repeated detail to render.
  if(!std::isfinite(forward) || !std::isfinite(lateral) ||
     !std::isfinite(distanceSquared) || distanceSquared<0.0)return false;
  // Preserve close detail while turning, including tiles behind the player.
  if(distanceSquared<=nearDetailRadiusSquared)return true;
  // Invalid camera parameters cannot admit all distant ornaments. Preserve
  // the near field and explicit diagnostics while the projection recovers.
  if(!validProjection)return false;
  if(denominator<=0.0)return true;
  // Two world units conservatively cover tile extent and projecting relief.
  // Test the expanded side planes without a per-tile square root or angle.
  return forward>=-2.0 &&
    std::abs(lateral)*denominator<=forward*sideScale+planeGuard;
 }

 // Signed camera distance along an exposed wall face's outward normal.
 // Keep every exposed face nearby and in diagnostics. At distance, the
 // etching projects at most .014 units from the wall; .05 also guards
 // grazing views without retaining a full tile of back-facing line work.
 static bool etchingFaceVisible(double outwardCameraDistance, double distanceSquared,
                                bool preserveAll=false) {
  return preserveAll || (std::isfinite(outwardCameraDistance) &&
    std::isfinite(distanceSquared) && distanceSquared>=0.0 &&
    (distanceSquared<=nearDetailRadiusSquared || outwardCameraDistance>=-.05));
 }

 bool ornamentVisible(CathedralOrnament ornament, double forward, double lateral,
                      double distanceSquared, bool preserveAll=false) const {
  if(preserveAll)return true;
  const double radius=cathedralOrnamentRadius(ornament);
  return distanceSquared>=0.0 && distanceSquared<=radius*radius &&
         potentiallyVisible(forward,lateral,distanceSquared);
 }
};
