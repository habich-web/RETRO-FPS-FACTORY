#include "../engine/src/cathedral_atmosphere.hpp"
#include <cassert>
#include <cmath>
#include <limits>
#include <iostream>
int main(){
 const auto small=cathedral::atmosphere(8,9,7,0);
 const auto large=cathedral::atmosphere(45,55,15,1);
 assert(small.start>=12.f && small.end>=45.f);
 assert(large.start>small.start && large.end>small.end);
 assert(large.end>large.start+19.f && large.end<=105.f);
 assert(small.blue>small.red && large.red>large.blue);
 const auto extreme=cathedral::atmosphere(std::numeric_limits<double>::infinity(),
      std::numeric_limits<double>::quiet_NaN(),-100,0);
 assert(std::isfinite(extreme.start) && std::isfinite(extreme.end));
 assert(extreme.end>extreme.start);
 std::cout<<"v1.05 atmosphere sizing and palettes: PASS\n";
}
