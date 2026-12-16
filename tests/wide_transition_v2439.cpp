#include "world.hpp"
#include "architecture_collision.hpp"
#include <cassert>
#include <iostream>
int World::width() const{return rows.empty()?0:int(rows[0].size());}
int World::height() const{return int(rows.size());}
bool World::solid(int x,int y) const{return x<0||y<0||x>=width()||y>=height()||rows[y][x]=='#';}
int main(){
 World isolated{{"#########","#.......#","#.#...#.#","#.......#","#.......#","#########"}};
 assert(!findWideRoomTransition(isolated,4,2).valid);
 World xspan{{"#########","#.......#","#.#...#.#","###...###","#.......#","#.......#","#########"}};
 auto a=findWideRoomTransition(xspan,4,3);assert(a.valid&&a.alongX);
 World yspan{{"#########","#..#.#..#","#..#.#..#","#.......#","#..#.#..#","#..#.#..#","#.......#","#########"}};
 // At (4,3) shoulders at (4,1),(4,5) are open; no fake transition.
 assert(!findWideRoomTransition(yspan,4,3).valid);
 std::cout<<"PASS structural shoulders and false-positive rejection\n";
}
