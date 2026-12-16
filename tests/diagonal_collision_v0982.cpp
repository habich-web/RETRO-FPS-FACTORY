#include "world.hpp"
#include <cassert>
int main(){
 World w{{"#######","#.....#","#.##..#","#.#...#","#.....#","#.....#","#######"}};
 // Tile (2,2) has both left and upper neighbors open; a 0.62 chamfer.
 assert(!w.solidPoint(2.12,2.12));
 assert(w.solidPoint(2.70,2.70));
 assert(w.canOccupy(2.14,2.14,.07));
 assert(!w.canOccupy(2.45,2.45,.07));
 assert(w.clearSegment(1.8,2.12,2.12,1.8));
 assert(!w.clearSegment(1.8,2.70,2.70,2.70));
 World flat=World::defaultWorld();assert(flat.canOccupy(2.5,2.5,.18));
}
