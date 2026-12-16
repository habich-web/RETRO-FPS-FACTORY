from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
for token in ('const unsigned leftRib=curvedVaultRib(', 'const unsigned rightRib=curvedVaultRib(', 'const bool connectedArch=leftRib==24 && rightRib==24;', 'if(connectedArch){++roomVaultPerimeterLinks', 'if(connectedArch){\n           glColor3f(.65f', '!std::isfinite(a.x)||!std::isfinite(a.y)||'):
 assert token in s,token
print('PASS connected bay safety')
