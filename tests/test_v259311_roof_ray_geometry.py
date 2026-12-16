from pathlib import Path
s=(Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
assert 'ROOF_RAY_GEOMETRY:' in s
assert 'roomHasVaultCanopy(candidate)' in s
assert 'roomUsesAdaptiveVault(candidate)' in s
assert 'candidate.ceil-ceiling' in s
assert 'roofDistance2>70.*70. && !roofEligible' in s
assert 'const bool expectedSubmission=roofEligible||planarCeiling;' in s
assert 'if(clear && room>=0)' in s
print('PASS: roof-ray geometry submission audit')
