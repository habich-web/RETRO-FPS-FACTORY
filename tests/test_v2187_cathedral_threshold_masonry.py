from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert "cathedralViewWallContinuity=cathedralAtmosphere;" in s
assert "cathedralThresholdMasonry=cathedralViewWallContinuity && !basalt && !metal && !legacyOrdinaryAtlas" in s
assert "(basalt || cathedralThresholdMasonry)?art.basalt" in s
assert "RETRO_FPS_LEGACY_CATHEDRAL_ORDINARY_WALLS" in s
assert "const bool metal=mat==7 && !gothicMasonryRoom;" in s
print("PASS v2187_cathedral_threshold_masonry")
