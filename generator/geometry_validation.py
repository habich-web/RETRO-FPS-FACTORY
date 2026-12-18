"""Deterministic topological validation for every generated playable map.
This verifies the ASCII world, not renderer mesh/roof visual coverage.
"""
from collections import deque

def validate_level(level, spawn=(1,1), exit_pos=None):
    lines=level.splitlines()
    issues=[]
    if not lines or not lines[0]: return ['empty map']
    width=len(lines[0]); height=len(lines)
    if any(len(row)!=width for row in lines): return ['ragged rows']
    supported = '#.OWCEsSrR'
    if any(c not in supported for row in lines for c in row):
        issues.append('unsupported tile')
    def walkable_tile(c):
        return c in supported and c not in '#W'
    if any(c!='#' for c in lines[0]+lines[-1]): issues.append('open north/south perimeter')
    if any(row[0]!='#' or row[-1]!='#' for row in lines): issues.append('open east/west perimeter')
    x,y=spawn
    if not (0<=x<width and 0<=y<height and walkable_tile(lines[y][x])):
        return issues+['spawn blocked']
    seen={(x,y)}; queue=deque([(x,y)])
    while queue:
        x,y=queue.popleft()
        for xx,yy in ((x+1,y),(x-1,y),(x,y+1),(x,y-1)):
            if 0<=xx<width and 0<=yy<height and walkable_tile(lines[yy][xx]) and (xx,yy) not in seen:
                seen.add((xx,yy));queue.append((xx,yy))
    walkable={(x,y) for y,row in enumerate(lines) for x,c in enumerate(row) if walkable_tile(c)}
    if seen!=walkable: issues.append(f'disconnected walkable tiles: {len(walkable-seen)}')
    if exit_pos is not None and tuple(exit_pos) not in seen: issues.append('exit unreachable')
    return issues
