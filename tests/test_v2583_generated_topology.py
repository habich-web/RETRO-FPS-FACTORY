from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'generator'))
from generate import generate
from geometry_validation import validate_level
for seed in (18484,24001,65123,98317,125829,*range(100)):
    size=25+2*(seed%8)
    level,exit_pos,_=generate(seed,size)
    assert not validate_level(level,exit_pos=exit_pos),(seed,validate_level(level,exit_pos=exit_pos))
assert validate_level('###\n#.#\n###',spawn=(0,0))==['spawn blocked']
assert 'disconnected' in ' '.join(validate_level('#####\n#.#.#\n#####'))
print('PASS: seeded topology, sealed perimeter, reachable exits, disconnected-map rejection')
