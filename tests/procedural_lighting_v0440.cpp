#include "procedural_lighting.hpp"
#include <cassert>
#include <cmath>
int main(){
 using namespace ProceduralLighting;
 auto a=sample(10.5f,10.5f,2),b=sample(10.5f,10.5f,2);
 assert(a.r==b.r&&a.g==b.g&&a.b==b.b);
 assert(a.r>=.76f&&a.g>=.77f&&a.b>=.81f);
 assert(faceShade(0)>faceShade(3));
 bool varied=false;
 for(int x=0;x<30;++x){auto c=sample(float(x),12.f,2);if(std::fabs(c.r-a.r)>.01f) varied=true;}
 assert(varied);
}
