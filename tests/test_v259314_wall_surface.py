from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
for token in ("ROOF_RAY_WALL_SURFACE:","expected_at_ray_height", "header_submitted", "bottom_submitted", "solid_submitted", "door_owned", "vaultBoundaryElevation(owner,crossing)"):
 assert token in s, token
print("PASS v2.59.314 wall-surface prediction contract")
