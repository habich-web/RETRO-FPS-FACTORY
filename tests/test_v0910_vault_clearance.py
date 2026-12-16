"""v0.91 numeric clearance and structural source regression checks."""
from pathlib import Path
import math
source=Path(__file__).resolve().parents[1].joinpath('engine/src/sector_demo.cpp').read_text()
assert 'const double vaultSpringZ=r.ceil-std::min(1.65,(r.ceil-floor)*.20);' in source
assert 'std::min(vaultSpringZ-.10,springZ+.62)' in source
assert 'std::min(top+.04,vaultSpringZ-.08)' in source
assert 'const double archApex=roofSpring-.16;' in source
for room_height in [6.5,7,8,10,12,16,24]:
    floor=0.;ceil=room_height
    top=ceil-.25
    vault_spring=ceil-min(1.65,(ceil-floor)*.20)
    spring=min(top-.75,vault_spring-.90)
    crown=min(vault_spring-.10,spring+.62)
    cap=min(top+.04,vault_spring-.08)
    arch_apex=vault_spring-.16
    assert spring < crown < vault_spring
    assert cap < vault_spring and arch_apex < vault_spring
print('v0.91: 7 height-dependent geometry clearance cases passed')
