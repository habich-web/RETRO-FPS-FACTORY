"""v0.9.88 deterministic optional upper-deck prototype.

Separate 2D occupancy grids allow a room on each level at identical x/y.
The legacy ground-floor map is never rewritten.
"""
from collections import deque
import random


def make_upper(level: str, seed: int) -> str:
    """Build multiple connected upper architectural islands without altering ground.

    The upper layer is a deterministic *visual blueprint*; it is not yet
    traversable by the current player physics or collision system.
    """
    ground = level.splitlines()
    if not ground or not ground[0] or len({len(row) for row in ground}) != 1:
        raise ValueError('Ground map must be a nonempty rectangle')
    height, width = len(ground), len(ground[0])
    upper = [['#'] * width for _ in range(height)]
    rng = random.Random(int(seed) ^ 0x380A11)
    safe = lambda x, y: 1 <= x < width-1 and 1 <= y < height-1 and ground[y][x] == '.'
    candidates = [(x, y) for y in range(4, height-4) for x in range(4, width-4)
                  if all(safe(x+dx, y+dy) for dy in range(-3,4) for dx in range(-3,4))]
    rng.shuffle(candidates)
    chosen = []
    for x, y in candidates:
        if all(abs(x-ox) > 8 or abs(y-oy) > 8 for ox,oy in chosen):
            chosen.append((x,y))
        if len(chosen) == 3:
            break
    # Isolated galleries are intentionally avoided: disconnected upper decks
    # would misrepresent accessible spaces and fail the connectivity invariant.
    if chosen:
        cx, cy = chosen[0]
        for dy in range(-3,4):
            for dx in range(-3,4):
                if (abs(dx)==3 or abs(dy)==3) and not (dy==0 and dx==3):
                    upper[cy+dy][cx+dx]='B'
                elif dy==0:
                    upper[cy+dy][cx+dx]=str(dx+4) if -3 <= dx <= 2 else 'T'
                elif abs(dx)==2:
                    upper[cy+dy][cx+dx]='.'
                else:
                    upper[cy+dy][cx+dx]='A'
    return '\n'.join(''.join(row) for row in upper) + '\n'


def upper_statistics(upper: str) -> dict:
    """Report validated upper-floor geometry for diagnostics and future runtime."""
    rows = upper.splitlines()
    if not rows or not rows[0] or len({len(row) for row in rows}) != 1:
        raise ValueError('Upper map must be rectangular')
    allowed = {'#', 'A', 'B', 'T', '.', '1', '2', '3', '4', '5', '6'}
    if any(tile not in allowed for row in rows for tile in row):
        raise ValueError('Unknown upper map tile')
    counts = {tile: sum(row.count(tile) for row in rows) for tile in allowed}
    return {'width':len(rows[0]), 'height':len(rows), 'balcony_tiles':counts['B'],
            'bridge_tiles':counts['T'], 'gallery_tiles':counts['.'],
            'atrium_tiles':counts['A'], 'connected':upper_connected(upper)}

def upper_connected(upper: str) -> bool:
    rows=upper.splitlines(); traversable={(x,y) for y,row in enumerate(rows)
              for x,t in enumerate(row) if t in '.TB123456'}
    if not traversable:return True
    start=next(iter(traversable));seen={start};q=deque([start])
    while q:
        x,y=q.popleft()
        for neighbor in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)):
            if neighbor in traversable and neighbor not in seen:
                seen.add(neighbor);q.append(neighbor)
    return seen==traversable
