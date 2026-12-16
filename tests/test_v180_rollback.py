from pathlib import Path
import hashlib
root=Path(__file__).resolve().parents[1]
s=(root/'engine/src/renderer.cpp').read_bytes()
assert hashlib.sha256(s).hexdigest()=='d94c84be31b5f387a874754e35d11949decea3c8f6d93a640cfa10e720c980e5'
assert b'v1.79: permanent cathedral wall grammar' not in s
assert b'zone==0 || zone==3' in s
print('PASS: v1.78 renderer foundations retained, with approved v1.81 placement change')
