from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
assert 'collarSoffit-.020' in s
assert 'collarTop+layer*.019' in s
assert 'vaultHeight((px+ix*kCollarHalf)/vaultHalf' in s
assert 'if(!std::isfinite(collarSoffit))continue;' in s
assert 'const double y0=soffit+.004+layer*.016;' not in s
print('PASS v219 springer attachment')
