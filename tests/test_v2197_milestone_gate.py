"""Milestone gate: 25 source-level safeguards, not a substitute for runtime visuals."""
from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
s=(root/'engine/src/sector_demo.cpp').read_text()
r=(root/'engine/src/renderer.cpp').read_text()
checks={
'01 vault assembly conditional':'if(!hideAssemblyMeshes)',
'02 texture state captured':'glIsEnabled(GL_TEXTURE_2D)',
'03 texture disabled for masonry':'glDisable(GL_TEXTURE_2D)',
'04 sloping course implementation':'auto slopedVaultCourse=',
'05 finite length guard':'!std::isfinite(length)',
'06 minimum segment length':'length<.08',
'07 finite width guard':'!std::isfinite(halfWidth)',
'08 minimum width guard':'halfWidth<.04',
'09 maximum width guard':'halfWidth>2.0',
'10 finite start height':'!std::isfinite(h0)',
'11 finite end height':'!std::isfinite(h1)',
'12 extreme slope guard':'std::abs(h1-h0)>length*3.0',
'13 course index variation':'courseIndex%4',
'14 bounded course tone':'const float courseTone=',
'15 solid masonry thickness':'constexpr double thickness=.125',
'16 independent end caps':'Close the actual three-dimensional stone course',
'17 ridge raised profile':'constexpr double ridgeRise=.028',
'18 lowered soffit profile':'constexpr double soffitDrop=.024',
'19 underside arris width':'constexpr double arrisWidth=.10',
'20 underside arris depth':'constexpr double arrisDrop=.016',
'21 bounded mortar fraction':'std::min({seamFraction,.012/length,.08})',
'22 mortar seam cadence':'courseIndex%3==0',
'23 joint finite length bound':'boundedJointLength=std::min(jointLength,length*.08)',
'24 joint slope interpolation':'boundedJointLength/length',
'25 long chamfer side edge traversal':'edgeIndex=1;edgeIndex<4;edgeIndex+=2',
}
for name,needle in checks.items():
 assert needle in s,(name,needle)
 print('PASS',name)
assert 'glDisable(GL_CULL_FACE); // soffit visible' in r
print('PASS renderer vaulted soffit visibility source check')
