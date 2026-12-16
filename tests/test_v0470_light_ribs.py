from pathlib import Path
p=Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp'
s=p.read_text()
def test_light_ribs_integrated():
 assert 'void drawMonumentalLightRibs(' in s
 assert 'drawMonumentalLightRibs(w,x,y,combat.profile.palette,sectorLight,frameTicks);' in s
 assert 'if(w.solid(nx,ny))continue;' in s
 assert 'wallMountedBox(x,y,face,.43,.57,.057,.066,.30,.77);' in s
if __name__=='__main__':
 test_light_ribs_integrated();print('PASS: v0.47.0 light-rib integration static checks')
