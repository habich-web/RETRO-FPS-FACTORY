from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'static bool isGothicMasonryKind(int kind){return kind>=72 && kind<=79;}' in s
assert 'const bool gothicStone=isGothicMasonryKind(r.kind);' in s
assert 'if(!ceiling && !r.outdoor && isGothicMasonryKind(r.kind)){' in s
assert 'if(!r.outdoor && isGothicMasonryKind(r.kind)){\n  glDisable(GL_TEXTURE_2D);' in s
assert 'const bool gothicDoor=(!room.outdoor && isGothicMasonryKind(room.kind)) || (!other.outdoor && isGothicMasonryKind(other.kind));' in s
assert 'const bool basalt=gothicMasonryRoom || mat==6;' in s
print('PASS: all Gothic masonry kinds share wall, floor, trim and door material policy')
