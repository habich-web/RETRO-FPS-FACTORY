from pathlib import Path
S=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
def test_effective_material_is_reported():
 assert 'gothic_context,effective_texture' in S
 assert 'wallAudit().gothicContext=gothicMasonryRoom;' in S
 assert 'gothicContext||material==6?"basalt"' in S
 assert 'const bool basalt=gothicMasonryRoom || mat==6;' in S
 assert 'const bool metal=mat==7 && !gothicMasonryRoom;' in S
def test_wall_audit_preserves_existing_columns():
 assert 'room,wall,neighbor,role,ax,ay,bx,by,low_a,low_b,high_a,high_b,material,width,max_height,suspect_tall,' in S
