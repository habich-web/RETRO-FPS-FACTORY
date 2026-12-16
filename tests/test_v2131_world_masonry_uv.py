from pathlib import Path
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
def test_world_anchored_masonry_uv():
 assert 'const bool worldMasonryUV=basalt;' in S
 assert 'const bool projectX=std::abs(b.x-a.x)>=std::abs(b.y-a.y);' in S
 assert 'worldMasonryUV?(projectX?point.x:point.y)*.32:localU' in S
 assert S.count('glTexCoord2d(masonryU(')==4
def test_industrial_materials_keep_local_uv():
 assert 'const bool basalt=gothicMasonryRoom || mat==6;' in S
 assert 'const bool metal=mat==7 && !gothicMasonryRoom;' in S
 assert 'worldMasonryUV?' in S
