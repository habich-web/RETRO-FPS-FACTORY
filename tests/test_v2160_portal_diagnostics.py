from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
for token in ['portal_candidates=%u','portal_full_height=%u','portal_invalid_pairs=%u','portal_no_spandrel=%u','++roomVaultPortalCandidates','++roomVaultPortalFullHeight','++roomVaultPortalInvalidPair','++roomVaultPortalNoSpandrel','++roomVaultPortalFullHeight']:
 assert token in s,token
assert s.count('if(reciprocalIt==adjacent.walls.end())continue;')==0
print('PASS v2.160 portal diagnostics')
