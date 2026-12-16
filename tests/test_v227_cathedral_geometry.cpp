#include "../engine/src/cathedral_geometry.hpp"
#include <cassert>
#include <cmath>
#include <limits>
int main(){
 using namespace cathedral;
 auto p=profile(12.,0.);
 assert(std::isfinite(p.elevation(0.,0.)));
 assert(std::abs(p.elevation(-1.,0.)-p.spring)<1e-8);
 assert(std::abs(p.elevation(1.,0.)-p.spring)<1e-8);
 assert(std::abs(p.elevation(0.,1.)-p.spring)<1e-8);
 assert(std::isfinite(p.elevation(std::numeric_limits<double>::quiet_NaN(),0.)));
 assert(std::isfinite(p.elevation(0.,std::numeric_limits<double>::infinity())));
 auto bad=profile(std::numeric_limits<double>::infinity(),0.);
 assert(std::isfinite(bad.elevation(0.,0.)));
 auto huge=profile(1e300,-1e300);
 assert(std::isfinite(huge.elevation(0.,0.)));
 auto stone=archStone(4.,2.,4.,1,3,0);
 assert(std::isfinite(stone.x0)&&std::isfinite(stone.z1));
}
