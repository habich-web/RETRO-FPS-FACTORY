from pathlib import Path
s=Path(__file__).resolve().parents[1].joinpath('engine/src/sector_demo.cpp').read_text()
assert 'const auto roofTriangleValid=' in s
assert 'reason=preflight' in s
assert 'reason=fan_preflight' in s
assert 'status=complete' in s
start=s.index('if(convexRemainder){\n    const auto anchor=')
end=s.index('}else{\n    std::fprintf(stderr,"ADAPTIVE_VAULT_UNFILLED:',start)
block=s[start:end]
assert block.index('roofTriangleValid(anchor') < block.index('subdivide(anchor')
assert block.index('if(recoveryComplete){') < block.index('subdivide(anchor')
assert 'ids.clear();' in block
print('PASS atomic_roof_fan_preflight')
