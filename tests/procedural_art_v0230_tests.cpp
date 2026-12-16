#include "procedural_sprite.hpp"
#include <cassert>
#include <cstdio>
int main(){
 std::array<int,3> palette{120,90,70};
 for(int style=3;style<=25;++style){
  auto a=procedural_art::sprite(style,123,palette);
  assert(a.size()==64u*64u*4u);
  assert(a==procedural_art::sprite(style,123,palette));
  assert(a!=procedural_art::sprite(style,124,palette));
  unsigned visible=0;for(size_t i=3;i<a.size();i+=4)visible+=(a[i]>0);
  assert(visible>150&&visible<4096);
 }
 std::puts("PASS: 23 procedural sprite styles, deterministic seeds, visible pixels, distinct seeds");
}
