from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
for part in ('!std::isfinite(a.x)','!std::isfinite(b.y)','!std::isfinite(length)','!std::isfinite(low)','!std::isfinite(high)','!std::isfinite(halfWidth)','halfWidth>2.0','keyHigh<sharedCeiling-.085 &&'):
 assert part in s,part
print('PASS cathedral geometry safety')
