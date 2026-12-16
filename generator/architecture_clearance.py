"""Seed-stable architectural placement planning and conservative clearance audit.
This is generation metadata; the native renderer does not yet consume these props.
"""
import random

def plan(level, seed, theme, clearance=0.12):
    rows=level.splitlines(); h=len(rows); w=len(rows[0]); rng=random.Random(seed ^ 0xA23C)
    objects=[]; doors=[]
    # Keep all candidate decorations inside open, walkable tiles and away from doors.
    for y in range(1,h-1):
        for x in range(1,w-1):
            if rows[y][x]!='.':continue
            if any(rows[yy][xx] in 'WCEsSrR' for yy in range(max(0,y-1),min(h,y+2)) for xx in range(max(0,x-1),min(w,x+2))):
                doors.append((x,y))
    blocked=set(doors)
    for y in range(2,h-2):
        for x in range(2,w-2):
            if rows[y][x]!='.' or (x,y) in blocked or rng.random()>.075:continue
            if any(abs(x-a['tile'][0])<=1 and abs(y-a['tile'][1])<=1 for a in objects):continue
            if any(abs(x-dx)<=1 and abs(y-dy)<=1 for dx,dy in blocked):continue
            radius=round(rng.uniform(.12,.24),3)
            objects.append({'id':f'ornament_{x}_{y}','tile':[x,y], 'kind':{'industrial':'pipe_base','crypt':'carved_plinth','reactor':'conduit_base','bunker':'reinforced_base'}[theme], 'bounds':[round(x+.5-radius,3),round(y+.5-radius,3),0,round(x+.5+radius,3),round(y+.5+radius,3),.7], 'clearance':clearance})
    return {'decorations':objects,'doorway_guard_tiles':[list(p) for p in sorted(blocked)]}

def validate_plan(plan):
    objs=plan['decorations']; blocked={tuple(t) for t in plan['doorway_guard_tiles']}
    issues=[]
    for i,a in enumerate(objs):
        x,y=a['tile']
        if any(abs(x-dx)<=1 and abs(y-dy)<=1 for dx,dy in blocked):issues.append('door guard violation: '+a['id'])
        for b in objs[i+1:]:
            if abs(x-b['tile'][0])<=1 and abs(y-b['tile'][1])<=1:issues.append('ornament clearance violation: '+a['id']+'/'+b['id'])
    return issues
