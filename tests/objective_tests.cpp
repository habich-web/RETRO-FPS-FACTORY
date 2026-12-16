#include "combat.hpp"
#include <cassert>
int main(){
 Combat c; c.enemies.resize(4);
 c.profile.objective="eliminate";c.kills=3;assert(!c.objectiveComplete());c.kills=4;assert(c.objectiveComplete());
 c.profile.objective="purge";c.kills=2;assert(!c.objectiveComplete());c.kills=3;assert(c.objectiveComplete());
 c.profile.objective="survive";c.elapsed=89;c.profile.surviveSeconds=90;assert(!c.objectiveComplete());
 c.elapsed=90;assert(c.objectiveComplete());c.playerHealth=0;assert(!c.objectiveComplete());
}
