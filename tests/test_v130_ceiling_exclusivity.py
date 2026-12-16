from pathlib import Path
import re
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
assert 'const unsigned localStyle=fixtureHash(x,y,combat.profile.palette);' in s
assert 'if((localStyle&3u)!=0u)' in s
assert re.search(r'if\(\(localStyle&3u\)!=0u\)\s*drawVaultedCeiling.*?else\s*drawComposedCeiling',s,re.S)
segment=s.split('const int roofOwner=dominantRoofFootprint(w,x,y);',1)[1].split('drawDoorPortal(w,x,y);',1)[0]
assert 'drawGrandNaveRoof(' not in segment
assert 'if(canDrawRoofAt(w,x,y,9))drawMonumentalCathedral' in segment
assert Path(__file__).resolve().parents[1].joinpath('docs/FUTURE_ROADMAP_PICKUP_ITEMS_2026-10-24.md').exists() or any('PICKUP' in p.name.upper() for p in Path(__file__).resolve().parents[1].joinpath('docs').glob('*'))
print('PASS: exclusive local ceilings and pickup roadmap preserved')
