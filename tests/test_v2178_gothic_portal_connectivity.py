from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
a=s.index('for(const auto& edge:vaultRoom.walls)');b=s.index('const double sharedCeiling=std::min(vaultRoom.ceil,adjacent.ceil);',a)
w=s[a:b]
assert 'const bool adjacentHasVault=roomHasVaultCanopy(adjacent)||roomUsesAdaptiveVault(adjacent);' in w
assert 'const bool adjacentGothic=isGothicMasonryKind(adjacent.kind);' in w
assert 'if(adjacent.outdoor || !(adjacentHasVault||adjacentGothic))continue;' in w
assert 'if(vaultRoom.ceil<=vaultRoom.floor+.5 || adjacent.ceil<=adjacent.floor+.5)' in w
for safety in ['reciprocalCount!=1','ownerCount!=1','hasLintel!=(reciprocalIt->lintel>0)','std::abs(edge.sill-reciprocalIt->sill)>.04','ceilingStep<=.55','passageHeight>=2.8']:
 assert safety in w,safety
print('PASS: Gothic nonvault portal eligibility, reciprocal ownership and clearance guards')
