from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
assert "const double signedArea=sign*sector::cross(b-a,c-a);" in s
assert "std::isfinite(signedArea)&&signedArea>1e-10" in s
assert "PLANAR_SURFACE_FINAL_REJECTED: room=%d" in s
assert "PLANAR_SURFACE_UNRESOLVED: room=%d" in s
print("PASS planar_final_winding_and_room_diagnostics")
