from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
R=(ROOT/'engine/src/renderer.cpp').read_text()
M=(ROOT/'engine/src/main.cpp').read_text()
def test_tile_radius_rejection():
 assert 'visibleRadiusSquared' in R and 'dx*dx+dy*dy>visibleRadiusSquared' in R
def test_enemy_radius_rejection():
 assert 'enemyDx*enemyDx+enemyDy*enemyDy>visibleRadiusSquared' in R
def test_perf_columns():
 assert 'avg_update_ms,avg_render_ms' in M
 assert 'perfUpdateTotal' in M and 'perfRenderTotal' in M
def test_original_render_and_ai_preserved():
 assert 'renderScene(world,player,combat,width,height' in M
 assert 'combat.update(world,player,dt)' in M
