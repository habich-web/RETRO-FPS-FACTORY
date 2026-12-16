#include "multifloor.hpp"
#include <cassert>
#include <fstream>
int main(){
 const char* path="multifloor_test_tmp.txt";
 {std::ofstream o(path);o<<"#####\n#...#\n#.A.#\n#TB.#\n#####\n";}
 MultiFloor m;assert(m.load(path,5,5));assert(m.present());
 assert(m.walkable(1,1));assert(m.walkable(1,3));assert(!m.walkable(2,2));
 assert(m.canOccupy(1.5,1.5,.2));assert(!m.canOccupy(2.5,2.5,.2));
 assert(m.clearSegment(1.5,1.5,2.5,1.5));
 assert(!m.clearSegment(1.5,1.5,2.5,2.5));
 assert(!m.canOccupy(1.1,1.5,.2));
 std::remove(path);
}
