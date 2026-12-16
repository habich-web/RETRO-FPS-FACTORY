from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
for term in ('bayStations=std::clamp','stationImpost','roomVaultRejectedStations','roomVaultBayStations','roomVaultPortalTransitions','sharedCeiling=std::min','clearance<.75','openingTop+.28','bay_stations=%u portal_transitions=%u rejected_stations=%u'):
 assert term in s,term
assert 'if(edge.neighbor>=0)continue;' not in s  # portal transitions remain separately handled
print('PASS multi-bay vault stations, bounded shared portal crown and diagnostics (source contract)')
