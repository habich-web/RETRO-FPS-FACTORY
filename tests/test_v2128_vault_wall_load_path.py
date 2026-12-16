from pathlib import Path

s=Path(__file__).resolve().parents[1].joinpath("engine/src/sector_demo.cpp").read_text()
def test_tiered_load_path_bounded():
    block=s.split("// v2.128: bounded tiered vault-to-wall load path.")[1].split("// v2.118:")[0]
    assert "panelHigh>archivoltApex+.43" in s.split("// v2.129:")[1].split("// v2.125:")[0]
    assert "std::min(panelHigh-.14,archivoltApex+.29)" in block
    assert "upperZ>lowerZ+.35" in block
    assert "segment(seat,lowerZ,knee,kneeZ" in block
    assert "segment(knee,kneeZ,crown,upperZ" in block
    assert "glBegin(GL_POLYGON)" not in block
