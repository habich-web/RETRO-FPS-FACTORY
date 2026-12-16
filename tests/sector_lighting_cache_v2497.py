from pathlib import Path
import re
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
start=s.index('static SectorAtmosphere sectorAtmosphere(')
end=s.index('static float lampPool(',start)
f=s[start:end]
for marker in ('std::array<Entry,256>','entry.palette==palette','entry.sx==sx','entry.sy==sy','h^=h>>13','h*=1274126177u','mood[theme][0]','entry={sx,sy,palette'):
 assert marker in f,marker
assert 'const bool distantIndoor=!outdoor(w,x,y);' in s
assert 'if(roofFootprintVisible && distantIndoor)' in s
assert 'if(owned==0 && distantIndoor && !w.solid(x,y)' in s
assert 'const int wallProbeMode=geometryProbeMode();' in s
print('PASS v2.497 sector-light cache and distant-tile shared checks')
