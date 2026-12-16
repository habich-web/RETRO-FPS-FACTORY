from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
src = (ROOT / 'engine/src/sector_demo.cpp').read_text()

def test_assembly_counters():
    assert 'ARCHITECTURE_ASSEMBLY_PLACEMENT:' in src
    for field in ('candidates','accepted','wallRejected','doorwayRejected','neighborRejected','meshBlocks'):
        assert field in src

def test_mesh_count_tracks_real_calls():
    assert src.count('++assemblyStats.meshBlocks;') == 2
    assert '++assemblyStats.accepted;' in src

def test_doorway_and_neighbor_checks_remain():
    assert 'architecture::invalidOverlap(piece,existing,.20)' in src
    assert 'door.otherRoom' in src

def test_version():
    assert (ROOT/'VERSION').read_text().strip() == '2.59.251'
