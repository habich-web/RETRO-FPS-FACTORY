from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = (ROOT / "engine/src/sector_demo.cpp").read_text()

def test_toggle_is_explicit():
    assert 'std::getenv("RETRO_FPS_HIDE_ASSEMBLIES")' in SRC

def test_toggle_preserves_placement():
    assert 'if(!hideAssemblyMeshes){' in SRC
    assert 'placedArchitecturalDetails.push_back({c,archRadius,archBottom,archTop,family,attachment});' in SRC

def test_visibility_diagnostics():
    assert 'ARCHITECTURE_ASSEMBLY_VISIBILITY:' in SRC
    assert 'drawnAssemblies' in SRC

def test_documentation():
    assert (ROOT / "docs/architecture/ARCHITECTURE_AB_COMPARISON.md").exists()
