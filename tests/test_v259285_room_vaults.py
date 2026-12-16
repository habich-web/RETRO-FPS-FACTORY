from pathlib import Path
s= (Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'ARCHITECTURE_ROOM_VAULTS:' in s
assert 'if(!hideAssemblyMeshes){\n   const GLboolean vaultTextured' in s
assert 'sector::locate(w,center)!=static_cast<int>(roomIndex)' in s
assert 'vaultRoom.ceil-vaultRoom.floorAt(center)<3.60' in s
assert 'curvedVaultRib(impost,center,spring,apex,.09)' in s
assert 'edge.neighbor>=0' in s
assert 'glDisable(GL_TEXTURE_2D)' in s
print('PASS room-wide vault geometry source contracts')
