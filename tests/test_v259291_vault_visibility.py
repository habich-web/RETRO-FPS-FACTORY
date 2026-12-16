"""Static guardrails for roof clearance and vaulted geometry (v2.59.292)."""
from pathlib import Path

def test_vault_crown_below_opaque_ceiling():
    source = (Path(__file__).resolve().parents[1] / "engine/src/sector_demo.cpp").read_text()
    assert "const double apex=vaultRoom.ceil-.72;" in source
    assert "const double ridge=std::min(apex-.08,spring+.72);" in source
    assert "if(headroom<4.15)" in source
    assert "roomVaultCeilingClearance" in source

def test_doors_and_room_bounds_still_protected():
    source = (Path(__file__).resolve().parents[1] / "engine/src/sector_demo.cpp").read_text()
    assert "edge.neighbor>=0)continue;" in source
    assert "sector::locate(w,q)!=static_cast<int>(roomIndex)" in source
    assert "clearance<.75" in source
