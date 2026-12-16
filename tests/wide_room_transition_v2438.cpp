#include "world.hpp"
#include "architecture_collision.hpp"
#include <cassert>
#include <iostream>
int World::width() const {return rows.empty()?0:int(rows[0].size());}
int World::height() const {return int(rows.size());}
bool World::solid(int x,int y) const {return y<0||y>=height()||x<0||x>=width()||rows[y][x]=='#';}
int main(){
 World x{{"#########","#.......#","#.......#","#.#...#.#","#.......#","#.......#","#########"}};
 auto a=findWideRoomTransition(x,4,3);assert(a.valid&&a.alongX);
 assert(!findWideRoomTransition(x,3,3).valid);
 World y{{"#########","#.......#","#...#...#","#.......#","#.......#","#.......#","#...#...#","#.......#","#########"}};
 auto b=findWideRoomTransition(y,4,4);assert(b.valid&&!b.alongX);
 World room{{"#########","#.......#","#.......#","#.......#","#.......#","#.......#","#########"}};
 assert(!findWideRoomTransition(room,4,3).valid);
 std::cout<<"PASS wide openings X/Y and no false positives in open rooms\n";
}
