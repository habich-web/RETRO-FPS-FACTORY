"""Read-only grid topology evidence; not rendered sector geometry."""
from collections import deque
import re

def snapshot(level, exit_pos, seed, revision):
    if type(seed) is not int or not isinstance(revision, str) or not re.fullmatch(r"[a-f0-9]{40}", revision):
        raise ValueError("Invalid evidence identity")
    rows = level.splitlines()
    if not rows or not rows[0] or any(len(row) != len(rows[0]) or set(row) - set("#.OWErRsSC") for row in rows):
        raise ValueError("Invalid grid")
    cells = {(x,y) for y,row in enumerate(rows) for x,tile in enumerate(row) if tile in ".OErRsSC"}
    start, goal = (1,1), tuple(exit_pos)
    if start not in cells or goal not in cells:
        raise ValueError("Invalid endpoints")
    edges = [(p,q) for p in sorted(cells) for q in ((p[0]+1,p[1]),(p[0],p[1]+1)) if q in cells]
    seen, queue = {start}, deque([start])
    while queue:
        x,y = queue.popleft()
        for q in ((x+1,y),(x-1,y),(x,y+1),(x,y-1)):
            if q in cells and q not in seen:
                seen.add(q)
                queue.append(q)
    return {"schema":1,"factory":"fps","revision":revision,"seed":seed,
            "params":{"width":len(rows[0]),"height":len(rows)},
            "topology":{"cells":sorted(cells),"edges":edges,"start":start,"goal":goal,
                        "reachable_count":len(seen),"goal_reachable":goal in seen},
            "status":"NOT_VERIFIED","reason":"Grid topology only; rendered sectors, triangles and RGB evidence missing",
            "promotion_authorized":False}
