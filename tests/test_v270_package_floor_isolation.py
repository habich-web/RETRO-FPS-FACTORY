from pathlib import Path
import re
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'cathedralFloor=0,cathedralFloorAlt=0' in s
assert 'a.cathedralFloor=cathedralFloorTexture(false)' in s
assert 'a.cathedralFloorAlt=cathedralFloorTexture(true)' in s
assert 'gothicFloor?(r.kind%3==0?art.cathedralFloorAlt:art.cathedralFloor)' in s
assert 'GLuint* targets[]={&a.wall,&a.floor,&a.ceiling}' in s
assert 'glDeleteTextures(30,oldIds)' in s and 'glDeleteTextures(30,ids)' in s
print('PASS: package floor texture cannot overwrite Gothic floor atlas')
