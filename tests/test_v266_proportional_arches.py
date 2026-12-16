from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'const double proportionalRise=std::clamp(span*.16,.72,1.65);' in s
assert 'const double ridge=spring+std::min(availableRise,proportionalRise);' in s
assert 'availableRise<=.16' in s
print('PASS proportional transverse arches')
