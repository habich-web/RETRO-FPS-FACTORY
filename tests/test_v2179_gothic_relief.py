from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const float lowerCourse=' in s and 'const float upperCourse=' in s
assert 'centralRecess' in s and 'centralRecess*blindArchRecess*pilasterHighlight' in s
assert 'for(double boundary:{.24,.275,.32,.36,.365,.37,.39,.415,.42,.64,.645,.685,.69,.735,.76,.82,.83,.885})' in s
assert 'GOTHIC_WALL_BASE_COLOR:' in s
assert 'if(neutralStone && !flatWallProbeActive)' in s
assert 'if(neutralStone)green=std::min(green,red*1.04f+.015f)' in s
print('PASS: wall string courses, explicit mesh breaks, neutral probe and color trace')
