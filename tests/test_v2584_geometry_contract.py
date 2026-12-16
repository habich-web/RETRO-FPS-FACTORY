from pathlib import Path
root=Path(__file__).resolve().parents[1]
gate=(root/'tools/quality_gate.py').read_text()
build=(root/'generator/build_game.py').read_text()
assert 'test_v2583_generated_topology.py' in gate
assert 'test_v2584_geometry_contract.py' in gate
assert 'validate_level(level, exit_pos=exit_pos)' in build
assert 'Generated map topology rejected:' in build
assert 'architecture_known_visual_defects' in gate
assert 'approved_visual_reference' in gate
print('PASS: map topology checked on generation and in mandatory release gate; visual blockers retained')
