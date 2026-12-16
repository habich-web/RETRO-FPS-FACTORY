// Include the renderer to exercise its actual private cache without a GL context.
// These tests call only CPU-side procedural queries.
#include "../engine/src/renderer.cpp"

namespace {
void require(bool condition,const char* message){
 if(!condition){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(EXIT_FAILURE);}
}
struct Sample {
 int zone,purpose,material,wallMaterial,dominantRoof,drawnRoof;
 std::array<bool,3> drawable;
};
std::vector<Sample> sample(const World& world,int seed){
 std::vector<Sample> result;
 for(int y=0;y<world.height();++y)for(int x=0;x<world.width();++x){
  // Render passes can ask for materials first. Do not prime their dependencies:
  // a stale material hit must not be hidden by earlier zone/purpose queries.
  const int material=architecturalMaterial(world,x,y,seed);
  const int purpose=roomPurpose(world,x,y,seed);
  result.push_back({spatialZone(world,x,y),purpose,material,
   architecturalWallMaterial(world,x,y,seed),dominantRoofFootprint(world,x,y),
   drawnRoofFootprintForTile(world,x,y),
   {canDrawRoofAt(world,x,y,5),canDrawRoofAt(world,x,y,7),canDrawRoofAt(world,x,y,9)}});
 }
 return result;
}
void requirePopulated(const World& world){
 require(architecturalQueryCache.active&&architecturalQueryCache.world==&world,"cache bound to current world");
 for(size_t i=0;i<size_t(world.width())*size_t(world.height());++i){
  require(architecturalQueryCache.zoneReady[i]==architecturalQueryCache.frameEpoch,"zone cache populated");
  require(architecturalQueryCache.purposeReady[i]==architecturalQueryCache.paletteEpoch,"purpose cache populated");
  require(architecturalQueryCache.materialReady[i]==architecturalQueryCache.paletteEpoch,"material cache populated");
  require(architecturalQueryCache.wallMaterialReady[i]==architecturalQueryCache.paletteEpoch,"wall material cache populated");
  require(architecturalQueryCache.dominantRoofReady[i]==architecturalQueryCache.frameEpoch,"dominant roof cache populated");
  require(architecturalQueryCache.drawnRoofReady[i]==architecturalQueryCache.frameEpoch,"drawn roof cache populated");
  for(const auto& ready:architecturalQueryCache.drawableRoofReady)
   require(ready[i]==architecturalQueryCache.frameEpoch,"drawable roof cache populated");
 }
}
void equal(const std::vector<Sample>& actual,const std::vector<Sample>& expected){
 require(actual.size()==expected.size(),"sample dimensions");
 for(size_t i=0;i<actual.size();++i){
  require(actual[i].zone==expected[i].zone,"stale spatial zone");
  require(actual[i].purpose==expected[i].purpose,"stale room purpose");
  require(actual[i].material==expected[i].material,"stale procedural material");
  require(actual[i].wallMaterial==expected[i].wallMaterial,"stale wall material");
  require(actual[i].dominantRoof==expected[i].dominantRoof,"stale dominant roof");
  require(actual[i].drawnRoof==expected[i].drawnRoof,"stale drawn roof");
  require(actual[i].drawable==expected[i].drawable,"stale roof eligibility");
 }
}
bool materialsDiffer(const std::vector<Sample>& a,const std::vector<Sample>& b){
 for(size_t i=0;i<a.size();++i)if(a[i].material!=b[i].material)return true;
 return false;
}
}

int main(){
 World world;
 world.rows=std::vector<std::string>(24,std::string(24,'.'));
 // Inactive queries provide the reference implementation on the same world.
 const auto original=sample(world,0);
 const auto changedSeed=sample(world,1);
 require(materialsDiffer(original,changedSeed),"seed fixture must change materials");
 {
  ArchitecturalFrameScope frame(world);
  equal(sample(world,0),original);
  requirePopulated(world);
  equal(sample(world,0),original); // Repeated reads use populated entries.
  equal(sample(world,1),changedSeed); // Seed switch in a live frame.
  requirePopulated(world);
  equal(sample(world,0),original); // Returning to an earlier seed.
  // A second read must use the cached result, including false/zero values.
  const auto i=size_t(4*world.width()+4);
  architecturalQueryCache.drawnRoofs[i]=123;
  require(drawnRoofFootprintForTile(world,4,4)==123,"drawn roof cache hit");
  architecturalQueryCache.dominantRoofs[i]=123;
  require(dominantRoofFootprint(world,4,4)==123,"dominant roof cache hit");
  architecturalQueryCache.drawableRoofs[2][i]=0;
  require(!canDrawRoofAt(world,4,4,9),"drawable roof cache hit");
  architecturalQueryCache.wallMaterials[i]=123;
  require(architecturalWallMaterial(world,4,4,0)==123,"wall material cache hit");
 }
 require(!architecturalQueryCache.active&&architecturalQueryCache.world==nullptr,"frame teardown");
 {
  ArchitecturalFrameScope frame(world);
  equal(sample(world,1),changedSeed); // Seed switch between frames.
 }
 // Regenerate at the same address and dimensions, retaining the seed.
 world.rows=std::vector<std::string>(24,std::string(24,'#'));
 for(int x=1;x<23;++x)world.rows[12][x]='.';
 const auto regenerated=sample(world,1);
 require(materialsDiffer(changedSeed,regenerated),"regeneration fixture must change materials");
 {
  ArchitecturalFrameScope frame(world);
  equal(sample(world,1),regenerated);
  requirePopulated(world);
 }
 // A different map with identical dimensions must not inherit the old slots.
 World other;
 other.rows=std::vector<std::string>(24,std::string(24,'.'));
 const auto otherReference=sample(other,1);
 require(materialsDiffer(regenerated,otherReference),"world-switch fixture must change materials");
 {
  ArchitecturalFrameScope frame(other);
  equal(sample(other,1),otherReference);
  requirePopulated(other);
  // Queries for another world must bypass the active world's cache.
  equal(sample(world,1),regenerated);
  equal(sample(other,1),otherReference);
 }
 {
  ArchitecturalFrameScope frame(world);
  equal(sample(world,1),regenerated);
 }
 // Restore the original map, then change dimensions to exercise reused slots.
 world.rows=std::vector<std::string>(24,std::string(24,'.'));
 {
  ArchitecturalFrameScope frame(world);
  equal(sample(world,0),original);
 }
 world.rows=std::vector<std::string>(12,std::string(48,'.'));
 const auto resized=sample(world,1);
 {
  ArchitecturalFrameScope frame(world);
  equal(sample(world,1),resized);
 }
 // Irregular rows, outdoor tiles and raised geometry retain their original
 // eligibility rules; invalid coordinates must bypass all cache storage.
 world.rows[4][4]='O';world.rows[5][5]='^';world.rows[6].resize(17);
 const auto mixed=sample(world,1);
 {
  ArchitecturalFrameScope frame(world);
  equal(sample(world,1),mixed);
  equal(sample(world,1),mixed);
  require(dominantRoofFootprint(world,-1,0)==0,"negative roof coordinate");
  require(drawnRoofFootprintForTile(world,world.width(),0)==0,"roof coordinate beyond map");
  require(!canDrawRoofAt(world,-1,0,9),"invalid anchor coordinate");
 }
 // Both stamp counters must safely recover from overflow.
 architecturalQueryCache.frameEpoch=std::numeric_limits<std::uint32_t>::max();
 architecturalQueryCache.paletteEpoch=std::numeric_limits<std::uint32_t>::max();
 {
  ArchitecturalFrameScope frame(world);
  equal(sample(world,1),mixed);
  requirePopulated(world);
  architecturalQueryCache.paletteEpoch=std::numeric_limits<std::uint32_t>::max();
  equal(sample(world,0),sample(World{world},0));
 }
 std::puts("PASS: procedural material cache invalidates after regeneration and seed changes");
}
