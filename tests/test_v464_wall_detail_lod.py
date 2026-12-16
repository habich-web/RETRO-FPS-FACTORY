from pathlib import Path
import re
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
assert 'kWallDetailRadiusSquared=24.0*24.0' in s
assert 'gArchitectureDiagnosticMode!=0' in s
assert s.count('if(fullWallDetail){')==1
section=s.split('if(fullWallDetail){',1)[1].split('\n   }',1)[0]
for name in ('drawMonumentalRelief','drawExteriorFacade','drawFunctionalInteriors','drawAmbientProp','drawMonumentalLightRibs'):
 assert len(re.findall(r'\b'+name+r'\(',section))==1,name
pre=s.split('if(fullWallDetail){',1)[0]
for name in ('drawArchitecture','drawComposedWall','drawRenaissanceFacade','drawCathedralPowerBays','drawArchitecturalSuperstructure'):
 assert re.search(r'\b'+name+r'\(w,x,y',pre),name
assert 'if(gArchitectureDiagnosticMode!=2)' in s
print('PASS wall_detail_lod_and_diagnostic_preservation')
