#include "../engine/src/cathedral_geometry.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
int main(){
 const auto p=cathedral::profile(10,0);
 assert(p.rise>=2.5);
 assert(p.elevation(0,0)<10.0);
 assert(p.elevation(0,0)-p.elevation(1,0)>2.5);
 assert(std::abs(p.elevation(-1,0)-p.elevation(1,0))<1e-9);
 assert(std::abs(p.elevation(0,-1)-p.elevation(0,1))<1e-9);
 for(int i=-10;i<=10;++i)for(int j=-10;j<=10;++j){auto z=p.elevation(i/10.0,j/10.0);assert(std::isfinite(z)&&z<=10.0&&z>=p.spring);}
 assert(cathedral::profile(6.5,0).elevation(0,0)<6.5);
 std::cout<<"v1.11 pronounced vault profile PASS\n";
}
