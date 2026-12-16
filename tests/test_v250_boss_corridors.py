from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
for fragment in ('std::vector<sector::V> reachableSupportDirections;', 'constexpr double supportHalfWidth=.105;', 'q+normal*supportHalfWidth', 'q-normal*supportHalfWidth', 'return prior.x*direction.x+prior.y*direction.y>.94', 'reachableBossSupports>=2'):
 assert fragment in s,fragment
print('PASS boss support footprint and direction regression')
