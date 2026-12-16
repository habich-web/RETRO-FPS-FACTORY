from pathlib import Path
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
def test_uv_audit_columns():
 assert "effective_texture,uv_axis,uv_start,uv_end" in S
 assert 'alongX?"world_x":"world_y"' in S
 assert '"local"' in S
 assert 'stone?(alongX?a.x:a.y)*.32:0.0' in S
 assert 'stone?(alongX?b.x:b.y)*.32:width*.32' in S
def test_material_uv_contract():
 assert 'const bool basalt=gothicMasonryRoom || mat==6;' in S
 assert 'const bool worldMasonryUV=basalt;' in S
