#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace cathedral {
// Atmospheric depth adapts to the chamber footprint rather than hiding its
// distant arches behind a fixed 36-unit fog wall. Values are OpenGL linear fog.
struct Atmosphere { float start,end,red,green,blue; };
inline Atmosphere atmosphere(double spanX,double spanY,double height,std::uint32_t seed) noexcept {
 const double x=std::isfinite(spanX)?std::max(0.0,spanX):0.0;
 const double y=std::isfinite(spanY)?std::max(0.0,spanY):0.0;
 const double z=std::isfinite(height)?std::max(0.0,height):0.0;
 const double diagonal=std::hypot(x,y);
 // Keep a large cathedral visible end-to-end while retaining distant haze.
 const float start=float(std::clamp(diagonal*.40+z*.35,12.0,40.0));
 const float end=float(std::clamp(diagonal*1.35+z*.8,45.0,105.0));
 const bool warm=(seed&1u)!=0;
 return {start,std::max(start+20.f,end),warm?.075f:.035f,
         warm?.065f:.070f,warm?.055f:.105f};
}
}
