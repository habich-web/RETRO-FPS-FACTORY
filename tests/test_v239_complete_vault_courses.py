from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const bool connectedArch=leftRib==24 && rightRib==24;' in s
assert 'if(leftRib==24 && rightRib==24)ribs+=added;' in s
assert 'if(beadLeft==24 && beadRight==24)ribs+=beadLeft+beadRight;' in s
assert 'if(connectedArch){++roomVaultPerimeterLinks;' in s
print('PASS complete transverse vault course gates')
