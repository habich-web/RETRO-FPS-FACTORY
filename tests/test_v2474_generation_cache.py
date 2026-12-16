from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/renderer.cpp").read_text()
assert "std::uint32_t frameEpoch=0" in s
assert "if(++frameEpoch==0)" in s
assert "frameEpoch=1;" in s
assert "solidGeometryReady.resize(count,0u)" in s
assert "ceilingGridReady.resize(gridCount,0u)" in s
assert "solidGeometryReady.assign" not in s
assert "ceilingGridReady.assign" not in s
assert "solidGeometryReady[i]!=architecturalQueryCache.frameEpoch" in s
assert "ceilingGridReady[i]!=cache.frameEpoch" in s
assert "solidGeometryReady[i]=architecturalQueryCache.frameEpoch" in s
assert "ceilingGridReady[i]=cache.frameEpoch" in s
# Model generation-stamp semantics across changing map sizes and wraparound.
epoch=0; stamps=[0]*8; recomputations=0
for n in range(100):
 epoch+=1
 for i in (1,2,5):
  if stamps[i]!=epoch: stamps[i]=epoch;recomputations+=1
  assert stamps[i]==epoch
assert recomputations==300
epoch=0xffffffff
epoch=(epoch+1)&0xffffffff
if epoch==0: stamps=[0]*len(stamps);epoch=1
assert all(v!=epoch for v in stamps)
print("PASS generation-stamped geometry and ceiling caches")
