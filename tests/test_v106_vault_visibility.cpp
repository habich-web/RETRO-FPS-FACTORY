#include "../engine/src/cathedral_geometry.hpp"
#include <cassert>
#include <iostream>
int main(){
 using cathedral::hasVaultCanopy;
 assert(hasVaultCanopy(false,72,4,12.,10.,9.));
 assert(hasVaultCanopy(false,73,6,6.,5.,6.5));
 assert(!hasVaultCanopy(true,72,4,12.,10.,9.));
 assert(!hasVaultCanopy(false,71,4,12.,10.,9.));
 assert(!hasVaultCanopy(false,72,3,12.,10.,9.));
 assert(!hasVaultCanopy(false,72,4,4.99,10.,9.));
 assert(!hasVaultCanopy(false,72,4,12.,4.99,9.));
 assert(!hasVaultCanopy(false,72,4,12.,10.,6.49));
 auto p=cathedral::profile(10.,0.);
 assert(p.elevation(0.,0.)>p.elevation(1.,0.));
 assert(p.elevation(0.,0.)>p.elevation(0.,1.));
 std::cout<<"v1.06.0 vault visibility predicates: PASS\n";
}
