#pragma once
#include <algorithm>
#include <cmath>
namespace cathedral {
// Smooth, bounded point-source falloff for the existing baked vertex-color renderer.
// This is not a shadow-casting or physically based lighting model.
inline float lightFalloff(double dx,double dy,double dz) noexcept {
 const double d2=dx*dx+dy*dy+dz*dz;
 if(!std::isfinite(d2)) return 0.f;
 const double radius=12.0;
 if(d2>=radius*radius) return 0.f;
 const double distance=std::sqrt(d2);
 const double envelope=std::clamp(1.0-distance/radius,0.0,1.0);
 const double smooth=envelope*envelope*(3.0-2.0*envelope);
 return float(1.45*smooth/(1.0+0.10*d2));
}
}
