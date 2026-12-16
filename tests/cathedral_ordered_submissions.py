"""Freeze geometry/color/state ordering across cathedral submission merges.
Run with Python; --probe PATH also writes a standalone C++ batch lifecycle test.
"""
from pathlib import Path
import hashlib
import re
import sys

source = (Path(__file__).resolve().parents[1] / "engine/src/sector_demo.cpp").read_text()
regions = [((' // v0.73: monumental cathedral', ' // v0.67: Cathedral-only'),
  '06f9c4467e81c0f0e3092b49f90cb148125690976dd831c431ed22cfb0f7a31c'),
 ((' // v0.67: Cathedral-only', '// Capture-only vault-room attribution.'),
  '5683b82d4b30c5dd2eae60701acdd75b197dee90f6929f2bce1c52fd9b33936d'),
 (('   const int segments=32;', '   // v2.07: vault perimeter bearing'),
  'c68ea9f625e98aa8ed8ff6c8223a0e02342f66211fbd3fe9ff85ebc6e5e5c1ef'),
 (('       for(int segment=-3;segment<=3;++segment)', '       // Projecting keystone relief'),
  '81feebaae98c764546ef36b0e6f937300a0ff13012ee7c40d8170574660b2090')]
for (start, end), expected in regions:
    region = source.split(start, 1)[1].split(end, 1)[0]
    tokens = re.sub(r"//[^\n]*", "", region)
    tokens = re.sub(r"(?:auditedBegin|countedBegin|wallBatch.begin)\(GL_\w+\);|(?:auditedEnd|countedEnd)\(\);|OrderedArchitectureBatch wallBatch;", "", tokens)
    tokens = re.sub(r"\s+", "", tokens)
    assert hashlib.sha256(tokens.encode()).hexdigest() == expected, start

# Compile the production helper against a fake GL recorder to check empty
# scopes, mode switches, repeated modes, early exits and balanced ownership.
helper = "class OrderedArchitectureBatch {" + source.split("class OrderedArchitectureBatch {", 1)[1].split("\n};", 1)[0] + "\n};"
probe = r'''#include <cassert>
#include <vector>
using GLenum = unsigned;
std::vector<unsigned> events;
bool open = false;
void auditedBegin(GLenum mode) { assert(!open); open=true; events.push_back(mode); }
void auditedEnd() { assert(open); open=false; events.push_back(0); }
''' + helper + r'''
void earlyExit() { OrderedArchitectureBatch b; b.begin(4); return; }
int main() {
 { OrderedArchitectureBatch b; }
 assert(events.empty());
 { OrderedArchitectureBatch b; b.begin(4); b.begin(4); b.begin(3); b.begin(3); b.begin(4); }
 assert((events == std::vector<unsigned>{4,0,3,0,4,0}));
 events.clear(); earlyExit();
 assert((events == std::vector<unsigned>{4,0})); assert(!open);
}
'''
if len(sys.argv) == 3 and sys.argv[1] == "--probe":
    Path(sys.argv[2]).write_text(probe)
print("PASS cathedral geometry/color/state ordering")
