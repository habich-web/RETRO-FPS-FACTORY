from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
decl='void litWallVertex(sector::V point,double z,float baseR,float baseG,float baseB,bool neutralStone=false,bool flatWallProbeActive=false,double wallBottom=0.0,double wallTop=10.0,double bayU=0.5);'
defn='void litWallVertex(sector::V point,double z,float baseR,float baseG,float baseB,bool neutralStone,bool flatWallProbeActive,double wallBottom,double wallTop,double bayU) {'
assert s.count(decl)==1 and s.count(defn)==1
assert 'void litWallVertex(sector::V point,double z,float baseR,float baseG,float baseB,bool neutralStone=false);' not in s
print('PASS forward declaration and definition have matching 10-parameter signatures')
