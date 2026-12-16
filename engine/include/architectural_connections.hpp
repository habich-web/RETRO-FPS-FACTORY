#pragma once
#include <cstdint>
#include <cmath>

// Shared native placement policy. An attachment permits a *small contact seam*,
// not unrestricted penetration. Zero means independent components.
namespace architecture {
struct Envelope { double x,y,radius,bottom,top; std::uint32_t attachment=0; };
inline bool overlapping(const Envelope& a,const Envelope& b,double margin=0.20){
 if(a.top<=b.bottom || b.top<=a.bottom)return false;
 const double dx=a.x-b.x,dy=a.y-b.y;
 const double r=a.radius+b.radius+margin;
 return dx*dx+dy*dy<r*r;
}
inline bool intentionalContact(const Envelope& a,const Envelope& b){
 if(!a.attachment || a.attachment!=b.attachment)return false;
 const double overlap=std::fmin(a.top,b.top)-std::fmax(a.bottom,b.bottom);
 if(overlap<=0 || overlap>0.12)return false;
 const double dx=a.x-b.x,dy=a.y-b.y;
 // Only allow shallow seams at the footprint edge, never deep intersections.
 const double distance=std::sqrt(dx*dx+dy*dy);
 return distance>=a.radius+b.radius-0.12;
}
inline bool invalidOverlap(const Envelope& a,const Envelope& b,double margin=0.20){
 return overlapping(a,b,margin) && !intentionalContact(a,b);
}
}
