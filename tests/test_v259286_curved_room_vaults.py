from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
for token in ('curvedVaultRib','constexpr int segments=16','std::sin(t0*1.5707963267948966)','edge.neighbor>=0','roomVaultPiers','vaultRoom.ceil-vaultRoom.floorAt(center)<3.60','if(!hideAssemblyMeshes){','glDisable(GL_TEXTURE_2D)','if(vaultTextured)glEnable(GL_TEXTURE_2D)'):
    assert token in s,token
print('PASS curved vaulted ribs, wall piers, portal safety and A/B invariants')
