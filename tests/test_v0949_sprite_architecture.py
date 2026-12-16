from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
RENDER=(ROOT/'engine/src/renderer.cpp').read_text()

def test_no_opaque_enemy_backplate():
 assert 'faction-colored backplate silhouette and moving limb accents' not in RENDER
 assert 'if(spriteTextures[0]){' in RENDER
 assert 'Removed the opaque faction backplate' in RENDER

def test_sprite_background_alpha_key():
 assert 'const Uint8 bgR=8,bgG=10,bgB=16;' in RENDER
 assert 'p[3]=(p[0]==bgR&&p[1]==bgG&&p[2]==bgB)?0:255;' in RENDER
 assert 'glEnable(GL_ALPHA_TEST)' in RENDER

def test_fixtures_are_sparser_and_shallower():
 assert '%3u!=0u)continue;' in RENDER
 assert 'wallMountedBox(x,y,face,.34,.66,.012,.085,.08,.92)' in RENDER
 assert '%29)==0' in RENDER
