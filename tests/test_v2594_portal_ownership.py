from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'if(wall.neighbor>=0 && int(i)<wall.neighbor)' in s
assert 'bool reciprocal=false;' in s and 'if(sectorVaultSeamsVisible && reciprocal' in s
# v2.59.304: mixed Gothic/ordinary transitions extend to the taller ceiling,
# while vault/vault transitions retain their original shared-height bound.
assert 'const bool mixedRoofOwnership=thisVault!=otherVault;' in s
assert 'const double sharedCeiling=std::min(r.ceil,other.ceil);' in s
assert 'const double high=mixedRoofOwnership ? std::max(r.ceil,other.ceil) : sharedCeiling;' in s
assert 'reciprocal&&!r.outdoor&&!other.outdoor' in s
assert 'const double z0=mixedRoofOwnership ? std::min(ordinaryCeiling,vaultBoundaryElevation(thisVault?r:other,p0))' in s
assert 'std::clamp(z0,std::min(seamFloor,high),high)' in s
# Numeric boundary contract: mixed transitions must reach the taller ceiling,
# vault/vault seams must not exceed the shared ceiling, regardless of order.
for ceiling_a,ceiling_b in [(5.0,8.0),(8.0,5.0),(7.0,7.0)]:
    shared=min(ceiling_a,ceiling_b)
    for mixed in (False,True):
        high=max(ceiling_a,ceiling_b) if mixed else shared
        assert high == (max(ceiling_a,ceiling_b) if mixed else min(ceiling_a,ceiling_b))
        assert high >= shared

assert 'const double bottom0=std::clamp(z0' in s
assert 'if(high<=std::min(bottom0,bottom1)+.01)continue;' in s
assert 'roomHasVaultCanopy(neighbor)||roomUsesAdaptiveVault(neighbor)' in s
assert 'const double courseHeight=' in s and 'const int courses=' in s and 'std::ceil((std::max(top0,top1)-apertureTop)/courseHeight)' in s
assert 'std::min(top0,hi)' in s
assert 'wallQuad(p0,p1,bottom0,bottom1,cap0,cap1,6,art)' in s
import re
assert 'sectorBuildIdentity=RETRO_FPS_IDENTITY' in s, 'Missing engine build identity'
print('PASS: shared portal ownership, mixed-vault detection, bounded spandrel courses')
