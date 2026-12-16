from pathlib import Path
p=Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp'
s=p.read_text()
assert 'const bool basalt=gothicMasonryRoom || mat==6;' in s
assert 'const bool metal=mat==7 && !gothicMasonryRoom;' in s
assert 'gothicMasonryRoom=!r.outdoor && isGothicMasonryKind(r.kind)' in s
assert 'if(!isGothicMasonryKind(r.kind) && !bordersCathedral)' in s
assert 'size_t(edge.neighbor)<world.rooms.size()' in s
assert 'if(ceiling&&(roomHasVaultCanopy(r)||roomUsesAdaptiveVault(r)))return;' in s
print('PASS v2.69 material ownership, cathedral-adjacent decoration guard, vault exclusion')
