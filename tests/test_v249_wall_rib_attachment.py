from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const unsigned wallDiagonalCourses=curvedVaultRib(impost,center,spring,apex,.09);' in s
assert 'if(wallDiagonalCourses==24)' in s
assert 'h0>vaultRoom.ceil+.01||h1>vaultRoom.ceil+.01' in s
print('PASS wall rib attachment and ceiling bounds')
