from pathlib import Path
import re
s=Path(__file__).resolve().parents[1].joinpath('engine/src/renderer.cpp').read_text()
assert 'constexpr double kRibUnderside=.733;' in s
assert 'constexpr double kRibThickness=.041;' in s
assert 'lane=-1;lane<=1;++lane' in s
assert 'const double h=kRibUnderside+.025*normalized*normalized;' in s
assert .733+.025+.041 < .807, 'ribs must not penetrate the continuous vault'
assert 'const double vaultHalf=3.79;' in s
assert 'return .807 + .042*edge*edge;' in s
print('PASS: v1.37 vault/rib vertical clearance and structural lane count')
