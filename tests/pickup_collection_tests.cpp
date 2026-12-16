#include "combat.hpp"
#include <cassert>

int main(){
 World w;
 w.rows={"WWWWWWW","W     W","W  W  W","W     W","W     W","WWWWWWW"};
 Player p;p.x=2.8;p.y=2.9;
 assert(w.canOccupy(p.x,p.y,p.radius));
 assert(!w.clearSegment(p.x,p.y,3.2,3.01));
 // Every pickup type must remain available across a blocking corner.
 for(int kind=0;kind<4;++kind){
  Combat c;c.playerHealth=50;c.ammo=0;
  c.pickups.push_back({3.2,3.01,kind==0,true,kind==2,kind==3});
  c.update(w,p,.016);
  assert(c.pickups[0].active&&c.pickupsCollected==0);
  assert(c.playerHealth==50&&c.ammo==0&&c.intelCollected==0&&!c.precisionUnlocked);
  Player nearby;nearby.x=3.3;nearby.y=3.3;
  assert(w.clearSegment(nearby.x,nearby.y,3.2,3.01));
  c.update(w,nearby,.016);
  assert(!c.pickups[0].active&&c.pickupsCollected==1);
  if(kind==0)assert(c.playerHealth==75);
  if(kind==1)assert(c.ammo==20);
  if(kind==2)assert(c.intelCollected==1);
  if(kind==3)assert(c.precisionUnlocked&&c.precisionAmmo==12&&c.weapon==3);
 }
 p.x=2.5;p.y=3.5;
 Combat c;c.precisionUnlocked=true;c.precisionAmmo=c.maxPrecisionAmmo;c.weapon=1;
 c.pickups.push_back({p.x,p.y,false,true,false,true});
 c.update(w,p,.016);
 assert(c.pickups[0].active&&c.pickupsCollected==0&&c.weapon==1);
 c.precisionAmmo-=2;
 c.update(w,p,.016);
 assert(!c.pickups[0].active&&c.pickupsCollected==1&&c.precisionAmmo==c.maxPrecisionAmmo);
 c.update(w,p,.016);
 assert(c.pickupsCollected==1);
 // A full ammo pool must not prevent acquiring the weapon itself.
 Combat unlock;unlock.precisionAmmo=unlock.maxPrecisionAmmo;
 unlock.pickups.push_back({p.x,p.y,false,true,false,true});
 unlock.update(w,p,.016);
 assert(unlock.precisionUnlocked&&unlock.weapon==3&&!unlock.pickups[0].active);
}
