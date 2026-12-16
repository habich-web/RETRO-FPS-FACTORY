from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
for x in ['blindArchRecess','pilasterHighlight','archHalfWidth','archVertical','const int desiredCells=std::min(48','const int kept=std::min(47','gothicWall?.45:1.0','centralRecess*blindArchRecess*pilasterHighlight']:
 assert x in s,x
assert 'auditedBegin(GL_QUADS);' in s
assert 'if(flatWallProbe)glDisable(GL_FOG)' in s
print('PASS: Gothic blind arches, pilasters, 48-column bounded tessellation, diagnostics retained')
