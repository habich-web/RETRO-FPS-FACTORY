"""Static geometry regression checks; not a substitute for Windows gameplay."""
from pathlib import Path
s= (Path(__file__).resolve().parents[1]/'engine/src/renderer.cpp').read_text()
assert 'const double startSoffit=safeSoffit(startX,startZ);' in s
assert 'const double finishSoffit=safeSoffit(finishX,finishZ);' in s
assert 'const double middleSoffit=safeSoffit(' in s
assert 'top0-correction,top1-correction,ribDepth,half' in s
assert 'midpointTop+ribDepth+clearance-middleSoffit' in s
assert 'const double correction=std::max({0.,' in s
print('PASS v2.211 lierne extended endpoint and midpoint clearance')
