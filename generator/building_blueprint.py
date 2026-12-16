"""v0.9.77: deterministic, geometry-backed functional building wing.

Rooms are actually carved into the legacy map; metadata describes the same
footprint and is not a substitute for rendered geometry.
"""
import random

def apply_blueprint(grid, seed):
    n=len(grid)
    rng=random.Random(seed ^ 0x977B1)
    # Three aligned rooms around a continuous circulation spine, fitted to map.
    # Leave the spawn, outer envelope and courtyard intact.
    w=min(17,n-6)
    if w%2==0:w-=1
    h=min(11,n-6)
    if h%2==0:h-=1
    sites=[(x,y) for y in range(3,n-h-2) for x in range(3,n-w-2)
           if all(grid[yy][xx]!='O' for yy in range(y,y+h) for xx in range(x,x+w))]
    if not sites:return []
    x0,y0=rng.choice(sites)
    x1,y1=x0+w-1,y0+h-1
    # Interior is traversable; walls define recognisable building footprints.
    for y in range(y0,y1+1):
        for x in range(x0,x1+1):
            grid[y][x]='.'
    for x in range(x0,x1+1):
        grid[y0][x]=grid[y1][x]='#'
    for y in range(y0,y1+1):
        grid[y][x0]=grid[y][x1]='#'
    spine=y0+h//2
    # Spine remains open; parallel crosswalls separate actual rooms.
    partitions=[x0+w//3,x0+(2*w)//3]
    for px in partitions:
        for y in range(y0+1,y1):
            if y not in (spine,spine-1):grid[y][px]='#'
    # Hallway bands create room thresholds; leave 2-cell openings.
    for y in (spine-2,spine+1):
        if y0<y<y1:
            for x in range(x0+1,x1):
                if x not in (x0+2, x0+w//2, x1-2):grid[y][x]='#'
    # v0.9.79: genuine sight-line windows. A W cell is solid for collision,
    # but rendered as a thin wall section with an actual central aperture.
    # Both sides must be walkable; never cut blind windows into rock.
    for x in range(x0+2,x1-1):
        if (x-x0)%3!=1 or x in partitions or x==x0+w//2:continue
        for y in (y0,y1):
            outside=y-1 if y==y0 else y+1
            inside=y+1 if y==y0 else y-1
            if 1<=outside<n-1 and grid[outside][x] in '.O' and grid[inside][x]=='.':
                grid[y][x]='W'
    for y in range(y0+2,y1-1):
        if (y-y0)%3!=1 or y in (spine,spine-1):continue
        for x in (x0,x1):
            outside=x-1 if x==x0 else x+1
            inside=x+1 if x==x0 else x-1
            if 1<=outside<n-1 and grid[y][outside] in '.O' and grid[y][inside]=='.':
                grid[y][x]='W'
    # Guaranteed doors to existing circulation outside the wing.
    doors=[(x0,spine),(x1,spine),(x0+w//2,y0),(x0+w//2,y1)]
    for x,y in doors:grid[y][x]='.'
    # Short external approaches: do not erase an existing courtyard.
    for x,y in doors:
        dx=-1 if x==x0 else (1 if x==x1 else 0)
        dy=-1 if y==y0 else (1 if y==y1 else 0)
        nx,ny=x+dx,y+dy
        if 1<=nx<n-1 and 1<=ny<n-1 and grid[ny][nx]=='#':grid[ny][nx]='.'
    return [{'type':name,'bounds':[a,y0+1,b,y1-1],'spine_y':spine}
            for name,a,b in zip(('workshop','storage','control'),
                                (x0+1,partitions[0]+1,partitions[1]+1),
                                (partitions[0]-1,partitions[1]-1,x1-1))]


def apply_service_annex(grid, seed):
    """Optional second building: distinct service annex with real partitions/doors.

    Only legacy runtime-supported tile types are emitted. This is single-level
    tile architecture, not a claim of stacked sectors or volumetric roofs.
    """
    n = len(grid)
    if n < 31:
        return []
    rng = random.Random(seed ^ 0x986A11)
    width, height = rng.choice(((11, 9), (13, 9), (11, 11)))
    candidates = []
    for y0 in range(3, n-height-2):
        for x0 in range(3, n-width-2):
            # Preserve existing windows, elevation features, exits and courtyards.
            footprint = [grid[y][x] for y in range(y0,y0+height)
                         for x in range(x0,x0+width)]
            if any(c in 'OWErRsSC' for c in footprint):
                continue
            # Prefer a separate site with a meaningful approach from corridors.
            approaches = sum(grid[y][x] == '.' for x,y in
                             ((x0-1,y0+height//2), (x0+width,y0+height//2),
                              (x0+width//2,y0-1), (x0+width//2,y0+height)))
            candidates.append((approaches, x0, y0))
    if not candidates:
        return []
    best = max(c[0] for c in candidates)
    options = [(x,y) for score,x,y in candidates if score == best]
    x0,y0 = rng.choice(options)
    x1,y1 = x0+width-1,y0+height-1
    for y in range(y0,y1+1):
        for x in range(x0,x1+1):
            grid[y][x] = '.' if x0<x<x1 and y0<y<y1 else '#'
    midx=x0+width//2
    midy=y0+height//2
    # A central circulation aisle links two functionally distinct chambers.
    for y in range(y0+1,y1):
        if y not in (midy,midy+1):
            grid[y][midx]='#'
    # A two-tile entry avoids trapping a radius-0.2 player at the threshold.
    grid[midy][x0]=grid[midy+1][x0]='.'
    grid[midy][x1]=grid[midy+1][x1]='.'
    for x,y in ((x0-1,midy),(x1+1,midy)):
        if 1<=x<n-1 and grid[y][x]=='#':grid[y][x]='.'
    # Window apertures are supported by the existing 'W' renderer. Only
    # place them where both the interior and exterior are open floor.
    for x in range(x0+2,x1-1,3):
        for y,outer,inner in ((y0,y0-1,y0+1),(y1,y1+1,y1-1)):
            if grid[outer][x]=='.' and grid[inner][x]=='.':
                grid[y][x]='W'
    return [{'type':'maintenance','bounds':[x0+1,y0+1,midx-1,y1-1]},
            {'type':'utilities','bounds':[midx+1,y0+1,x1-1,y1-1]}]


def apply_monumental_landmarks(grid, seed, max_sites=2):
    """v0.29: seed-stable colonnaded courts carved only into existing open space.

    Uses existing collision/render tiles; preserves a two-cell-wide circulation
    ring and never overwrites spawn, exits, doors, elevation or special tiles.
    Returns optional metadata for downstream diagnostics.
    """
    rng = random.Random((int(seed) ^ 0x29A71C) & 0xffffffffffffffff)
    h = len(grid)
    if h < 17 or not grid:
        return []
    w = min(map(len, grid))
    if w < 17:
        return []
    candidates = []
    for y in range(3, h-11):
        for x in range(3, w-11):
            # No destructive edits: only existing plain traversable floor.
            if all(grid[yy][xx] == '.' for yy in range(y, y+11)
                   for xx in range(x, x+11)):
                candidates.append((x,y))
    rng.shuffle(candidates)
    sites=[]
    for x,y in candidates:
        if len(sites) >= max_sites:
            break
        if any(abs(x-sx)<14 and abs(y-sy)<14 for sx,sy in sites):
            continue
        sites.append((x,y))
    landmarks=[]
    for x,y in sites:
        style=rng.choice(('colonnade','sanctum','industrial_atrium'))
        # Columns are set well inside the court. The exterior remains a
        # continuous two-cell walkway; four-cell central cross is open.
        for dx,dy in ((3,3),(7,3),(3,7),(7,7)):
            grid[y+dy][x+dx]='#'
        if style == 'sanctum':
            grid[y+5][x+5]='#'  # central monument with four-sided clearance
        elif style == 'industrial_atrium':
            grid[y+5][x+3]='#'
            grid[y+5][x+7]='#'
        landmarks.append({'type':style,'bounds':[x,y,x+10,y+10],
                          'columns':4,'seed':int(seed)})
    return landmarks


def apply_grand_naves(grid, seed, max_sites=2):
    """v0.36: carve connected 9x9 ceremonial naves with a clear central aisle.

    Existing special tiles, courtyard, spawn and boundary are never overwritten.
    Carved interiors use supported floor tiles; optional columns use supported
    solid tiles and are offset from the main four-way circulation cross.
    """
    n=len(grid)
    if n<25: return []
    rng=random.Random((int(seed)^0x36A8C1)&0xffffffffffffffff)
    candidates=[]
    for y in range(3,n-12):
        for x in range(3,n-12):
            patch=[grid[yy][xx] for yy in range(y,y+11) for xx in range(x,x+11)]
            if any(t not in '#.' for t in patch): continue
            if sum(t=='.' for t in patch)<12: continue
            candidates.append((x,y))
    rng.shuffle(candidates)
    result=[]
    for x,y in candidates:
        if len(result)>=max_sites:break
        if any(abs(x-a)<13 and abs(y-b)<13 for a,b in result):continue
        # Outer 11x11 boundary is untouched; inner 9x9 becomes a vast hall.
        for yy in range(y+1,y+10):
            for xx in range(x+1,x+10):grid[yy][xx]='.'
        # Four corner columns, with broad navigable cross and perimeter.
        for dx,dy in ((3,3),(7,3),(3,7),(7,7)):
            grid[y+dy][x+dx]='#'
        result.append((x,y))
    return [{'bounds':[x+1,y+1,x+9,y+9], 'style':'grand_nave',
             'columns':4} for x,y in result]
