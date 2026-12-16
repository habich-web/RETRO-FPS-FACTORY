#!/usr/bin/env python3
"""Deterministic, independently named maze-like FPS map generator."""
import argparse
import hashlib
import json
import random
from collections import deque
from pathlib import Path

def generate(seed: int, size: int = 25):
    if not 9 <= size <= 99 or size % 2 == 0:
        raise ValueError('size must be odd and in [9,99]')
    rng = random.Random(seed)
    grid = [['#'] * size for _ in range(size)]
    stack = [(1, 1)]
    grid[1][1] = '.'
    while stack:
        x, y = stack[-1]
        neighbors = [(x+dx,y+dy,x+dx//2,y+dy//2) for dx,dy in ((2,0),(-2,0),(0,2),(0,-2)) if 1<=x+dx<size-1 and 1<=y+dy<size-1 and grid[y+dy][x+dx]=='#']
        if not neighbors:
            stack.pop()
            continue
        nx,ny,mx,my = rng.choice(neighbors)
        grid[my][mx] = grid[ny][nx] = '.'
        stack.append((nx,ny))
    # v0.9.0: connected architectural rooms, optional loops and recognizable
    # landmarks. All carved tiles use the existing runtime's '.' floor format.
    rooms = []
    for _ in range(max(4, size // 5)):
        w, h = rng.choice((3, 5, 7)), rng.choice((3, 5, 7))
        x0, y0 = rng.randrange(1, size - w), rng.randrange(1, size - h)
        for yy in range(y0, y0 + h):
            for xx in range(x0, x0 + w):
                grid[yy][xx] = '.'
        rooms.append((x0+w//2, y0+h//2))
    # v0.61: guaranteed monumental nave, not merely decorative corridor trim.
    # Its 9x11 open footprint creates a recognizable large-scale spatial landmark.
    nave_w = min(11, size - 4)
    nave_h = min(9, size - 4)
    nx = (size - nave_w) // 2
    ny = (size - nave_h) // 2
    for yy in range(ny, ny + nave_h):
        for xx in range(nx, nx + nave_w):
            grid[yy][xx] = '.'
    nave_center = (nx + nave_w // 2, ny + nave_h // 2)
    # Four heavy corner buttresses frame the hall while preserving its open nave.
    for px in (nx + 1, nx + nave_w - 2):
        for py in (ny + 1, ny + nave_h - 2):
            if (px, py) != nave_center:
                grid[py][px] = '#'
    rooms.append(nave_center)
    # Guaranteed traversable connections between room centers; the preexisting
    # maze adds alternative routes, so this does not create isolated arenas.
    for (ax, ay), (bx, by) in zip(rooms, rooms[1:]):
        if rng.randrange(2):
            for x in range(min(ax,bx),max(ax,bx)+1): grid[ay][x]='.'
            for y in range(min(ay,by),max(ay,by)+1): grid[y][bx]='.'
        else:
            for y in range(min(ay,by),max(ay,by)+1): grid[y][ax]='.'
            for x in range(min(ax,bx),max(ax,bx)+1): grid[by][x]='.'
    # Two large landmark spaces (cross-shaped reactor/altar and a ring-shaped
    # gallery). They are architectural silhouettes, not unsupported tile types.
    cx,cy=rooms[len(rooms)//2]
    for d in range(-3,4):
        if 1 <= cx+d < size-1: grid[cy][cx+d]='.'
        if 1 <= cy+d < size-1: grid[cy+d][cx]='.'
    rx,ry=rooms[-1]
    if 4 <= rx < size-4 and 4 <= ry < size-4:
        for d in range(-3,4):
            grid[ry-3][rx+d]=grid[ry+3][rx+d]='.'
            grid[ry+d][rx-3]=grid[ry+d][rx+3]='.'
    # Optional loops improve route choice and flanking opportunities.
    for _ in range(size):
        x,y=rng.randrange(2,size-2),rng.randrange(2,size-2)
        if grid[y][x]=='#' and ((grid[y][x-1]=='.' and grid[y][x+1]=='.') or (grid[y-1][x]=='.' and grid[y+1][x]=='.')):
            grid[y][x]='.'
    # v0.9.29: connected side alcoves off existing corridors. A one-cell
    # doorway is carved first, so these rooms never become isolated islands.
    alcoves = 0
    for _ in range(size * 3):
        if alcoves >= max(2, size // 9):
            break
        x, y = rng.randrange(3, size-3), rng.randrange(3, size-3)
        if grid[y][x] != '#' or any(grid[yy][xx] != '#' for yy in range(y-1,y+2) for xx in range(x-1,x+2)):
            continue
        doors = [(x-2,y), (x+2,y), (x,y-2), (x,y+2)]
        rng.shuffle(doors)
        for dx,dy in doors:
            if grid[dy][dx] == '.':
                grid[y][x] = '.'
                grid[(y+dy)//2][(x+dx)//2] = '.'
                # Decorated niches use the existing walkable tile format.
                for yy in range(y-1,y+2):
                    for xx in range(x-1,x+2):
                        grid[yy][xx] = '.'
                alcoves += 1
                break
    # v0.9.30: seed-dependent encounter courtyards and secondary routes.
    # Keep the outer boundary intact and carve only walkable legacy tiles.
    for _ in range(1 + seed % 3):
        width = rng.choice((3, 5))
        height = rng.choice((3, 5))
        ax = rng.randrange(2, size-width-1)
        ay = rng.randrange(2, size-height-1)
        for yy in range(ay, ay+height):
            for xx in range(ax, ax+width):
                grid[yy][xx] = '.'
        # Guaranteed corridor connection to the original network via a room center.
        tx,ty = rng.choice(rooms)
        cx,cy=ax+width//2,ay+height//2
        for xx in range(min(cx,tx),max(cx,tx)+1): grid[cy][xx]='.'
        for yy in range(min(cy,ty),max(cy,ty)+1): grid[yy][tx]='.'
    # v0.9.70: outdoor space is a deliberate large courtyard, not scattered
    # tiny roofless cells. Keep a structural perimeter and select a site near
    # an existing room to avoid implausibly long access corridors.
    side = min(9, size - 6)
    if side % 2 == 0: side -= 1
    candidates = [(x,y) for y in range(3,size-side-2)
                  for x in range(3,size-side-2)]
    if candidates:
        # Deterministic variety within the best accessible architectural sites.
        ranked = sorted(candidates, key=lambda pos: (
            min(abs(pos[0]+side//2-rx)+abs(pos[1]+side//2-ry)
                for rx,ry in rooms),
            abs(pos[0]+side//2-size//2)+abs(pos[1]+side//2-size//2)))
        ox,oy = rng.choice(ranked[:min(12,len(ranked))])
        for yy in range(oy,oy+side):
            for xx in range(ox,ox+side):
                grid[yy][xx]='O'
        cx,cy=ox+side//2,oy+side//2
        tx,ty=min(rooms,key=lambda room:abs(room[0]-cx)+abs(room[1]-cy))
        # Carve a covered access route, never replace outdoor cells with roof.
        for xx in range(min(cx,tx),max(cx,tx)+1):
            if grid[cy][xx]=='#': grid[cy][xx]='.'
        for yy in range(min(cy,ty),max(cy,ty)+1):
            if grid[yy][tx]=='#': grid[yy][tx]='.'
    # Architectural chamfer markers live inside solid tiles. They are only
    # visual: the existing square collision remains conservative/safe.
    # Distinctive side branches with a single opening for optional exploration.
    for _ in range(max(2,size//12)):
        x,y=rng.randrange(2,size-2),rng.randrange(2,size-2)
        if grid[y][x] not in '.O': continue
        directions=[(1,0),(-1,0),(0,1),(0,-1)]
        rng.shuffle(directions)
        for dx,dy in directions:
            if all(1<=x+dx*k<size-1 and 1<=y+dy*k<size-1 and grid[y+dy*k][x+dx*k]=='#' for k in (1,2)):
                grid[y+dy][x+dx]='.'
                grid[y+2*dy][x+2*dx]='.'
                break
    # v0.9.38: compact exploration districts. Reuse supported floor/wall tiles;
    # keep every new area connected to the established corridor network.
    # Select from existing floors rather than making unconnected chambers.
    existing = [(x,y) for y in range(2,size-2) for x in range(2,size-2)
                if grid[y][x] == '.']
    rng.shuffle(existing)
    for x,y in existing[:max(3,size//6)]:
        # Small asymmetric side chambers and offset passages create landmarks.
        dx,dy=rng.choice(((1,0),(-1,0),(0,1),(0,-1)))
        depth=rng.choice((2,3,4))
        for step in range(1,depth+1):
            px,py=x+dx*step,y+dy*step
            if not (1<=px<size-1 and 1<=py<size-1):break
            grid[py][px]='.'
            if step==depth and rng.randrange(2):
                sx,sy=-dy,dx
                for side in (-1,1):
                    xx,yy=px+sx*side,py+sy*side
                    if 1<=xx<size-1 and 1<=yy<size-1:grid[yy][xx]='.'
    # Connect nearby walkable regions through short alternative passages.
    # Each shortcut opens only wall cells adjacent to two existing floors.
    candidates=[]
    for y in range(2,size-2):
        for x in range(2,size-2):
            if grid[y][x]!='#':continue
            horizontal=grid[y][x-1]==grid[y][x+1]=='.'
            vertical=grid[y-1][x]==grid[y+1][x]=='.'
            if horizontal or vertical:candidates.append((x,y))
    rng.shuffle(candidates)
    for x,y in candidates[:max(2,size//4)]:grid[y][x]='.'
    # v0.9.77: real aligned building wing, with partition walls, functional
    # room boundaries, circulation spine and exterior entrances.
    from building_blueprint import apply_blueprint, apply_service_annex
    apply_blueprint(grid,seed)
    apply_service_annex(grid,seed)
    from building_blueprint import apply_monumental_landmarks
    apply_monumental_landmarks(grid, seed)
    # v0.36: major 9x9 structural naves, before global connectivity repair.
    from building_blueprint import apply_grand_naves
    apply_grand_naves(grid, seed)
    # v0.62: finalize the signature nave AFTER all later district passes.
    # Earlier passes could overwrite its buttresses and roofed floor tiles.
    # Keep a 3-tile-wide axial aisle, a broad transverse aisle, and four
    # substantial 2x2 corner piers. These are actual solid collision tiles.
    if size >= 21:
        hall_w, hall_h = 11, 9
        hx, hy = (size-hall_w)//2, (size-hall_h)//2
        for yy in range(hy, hy+hall_h):
            for xx in range(hx, hx+hall_w):
                grid[yy][xx] = '.'
        for px in (hx+1, hx+hall_w-3):
            for py in (hy+1, hy+hall_h-3):
                for dy in range(2):
                    for dx in range(2):
                        grid[py+dy][px+dx] = '#'
        # Axial entrances remain unobstructed on all four faces.
        for xx in range(hx, hx+hall_w):
            for yy in range(hy+hall_h//2-1, hy+hall_h//2+2):
                grid[yy][xx] = '.'
        for yy in range(hy, hy+hall_h):
            for xx in range(hx+hall_w//2-1, hx+hall_w//2+2):
                grid[yy][xx] = '.'
    # v0.99.0: monumental composition — paired side chapels and a ceremonial
    # axial approach.  All features use existing floor/wall tiles and remain
    # inside the map perimeter; the subsequent connectivity pass remains active.
    if size >= 25:
        # The central nave retains its four solid piers.  Side chapels flank
        # the long axis; each has a 3-tile-wide opening onto the nave.
        chapel_depth = 3
        chapel_width = 5
        for side in (-1, 1):
            chapel_x0 = hx + (hall_w-chapel_width)//2
            chapel_y0 = hy-chapel_depth if side < 0 else hy+hall_h
            if chapel_y0 < 2 or chapel_y0+chapel_depth >= size-2:
                continue
            for yy in range(chapel_y0, chapel_y0+chapel_depth):
                for xx in range(chapel_x0, chapel_x0+chapel_width):
                    grid[yy][xx]='.'
            # A shallow central altar dais is represented by a traversable
            # open footprint, not an impassable decorative prop.
            entrance_y = hy if side < 0 else hy+hall_h-1
            for xx in range(chapel_x0+1,chapel_x0+chapel_width-1):
                grid[entrance_y][xx]='.'
        # Long unobstructed sightline through the nave, connecting both
        # side chapels while keeping the solid corner piers intact.
        center_x=hx+hall_w//2
        for yy in range(max(1,hy-3),min(size-1,hy+hall_h+3)):
            for xx in range(center_x-1,center_x+2):
                grid[yy][xx]='.'
    # Repair disconnected islands from older room-carving stages. Every
    # traversable cell must be reachable from the player spawn.
    def reachable():
        found={(1,1)}; q=deque([(1,1)])
        while q:
            x,y=q.popleft()
            for dx,dy in ((1,0),(-1,0),(0,1),(0,-1)):
                nx,ny=x+dx,y+dy
                if 0<=nx<size and 0<=ny<size and grid[ny][nx] in '.O' and (nx,ny) not in found:
                    found.add((nx,ny));q.append((nx,ny))
        return found
    # v0.9.39: repair whole disconnected components, not individual tiles.
    # The old algorithm flood-filled the entire map after EACH island tile;
    # this version performs a flood-fill per disconnected COMPONENT instead.
    connected=reachable()
    pending={(x,y) for y in range(1,size-1) for x in range(1,size-1)
             if grid[y][x] in '.O' and (x,y) not in connected}
    while pending:
        start=min(pending)
        component={start}; q=deque([start]); pending.remove(start)
        while q:
            x,y=q.popleft()
            for dx,dy in ((1,0),(-1,0),(0,1),(0,-1)):
                p=(x+dx,y+dy)
                if p in pending:
                    pending.remove(p); component.add(p); q.append(p)
        # v0.9.87: multi-source shortest bridge. Previous implementation built
        # component x connected Cartesian pairs (quadratic in floor area) and
        # repeatedly timed out on larger procedural maps. A bounded BFS visits
        # each tile at most once and does not erase windows or elevation tiles.
        frontier=deque(sorted(component))
        predecessor={p:None for p in component}
        target=None
        while frontier and target is None:
            x,y=frontier.popleft()
            if (x,y) in connected:
                target=(x,y)
                break
            for dx,dy in ((0,-1),(-1,0),(1,0),(0,1)):
                nx,ny=x+dx,y+dy
                nxt=(nx,ny)
                if (not (1<=nx<size-1 and 1<=ny<size-1)
                        or nxt in predecessor or grid[ny][nx] not in '#.O'):
                    continue
                predecessor[nxt]=(x,y)
                frontier.append(nxt)
        if target is None:
            raise RuntimeError('No safe bridge between procedural regions')
        cursor=target
        while cursor is not None:
            x,y=cursor
            if grid[y][x]=='#':grid[y][x]='.'
            cursor=predecessor[cursor]
        # A bridge may connect additional components: refresh once per bridge.
        connected=reachable()
        pending.difference_update(connected)
    # Always retain a traversable spawn tile, including small maps.
    grid[1][1] = '.'
    distances={(1,1):0}; queue=deque([(1,1)])
    while queue:
        x,y=queue.popleft()
        for dx,dy in ((1,0),(-1,0),(0,1),(0,-1)):
            p=(x+dx,y+dy)
            if grid[p[1]][p[0]] in '.O' and p not in distances:
                distances[p]=distances[(x,y)]+1
                queue.append(p)
    ex,ey=max(distances,key=distances.get)
    grid[ey][ex]='E'
    # v0.9.71: self-contained elevated walkway and stairs, with flat entry/exit.
    # Each three-tile feature stays within a spacious room, never outdoors.
    placed=0
    for y in range(3,size-3):
        for x in range(3,size-5):
            if placed>=2: break
            if (x+y+seed)%7: continue
            if all(grid[yy][xx]=='.' for yy in range(y-1,y+2) for xx in range(x-1,x+4)):
                if (x,y) != (1,1) and (ex,ey) not in [(x+k,y) for k in range(3)]:
                    a,b=('s','S') if placed==0 else ('r','R')
                    grid[y][x:x+3]=[a,'C',b]
                    placed+=1
        if placed>=2: break
    # v0.9.85: repair rare inaccessible exits after structural elevation placement.
    # Use a player-radius-aware route check rather than tile-only flood fill.
    if not collision_safe_route(grid,(1,1),(ex,ey),.20):
        # Deterministic emergency corridor, including floor-height normalization.
        # Keep the outer wall intact and avoid changing other accessible regions.
        x,y=1,1
        while x!=ex:
            x+=1 if ex>x else -1
            grid[y][x]='.'
        while y!=ey:
            y+=1 if ey>y else -1
            grid[y][x]='.'
        grid[ey][ex]='E'
        if not collision_safe_route(grid,(1,1),(ex,ey),.20):
            raise RuntimeError('Cannot repair radius-aware spawn-to-exit route')
    # A late connectivity bridge can change the neighbors of a facade window.
    # Never leave a visible aperture opening into a solid wall.
    for wy in range(1,size-1):
        for wx in range(1,size-1):
            if grid[wy][wx] != 'W':continue
            horizontal=(grid[wy][wx-1] not in '#W' and grid[wy][wx+1] not in '#W')
            vertical=(grid[wy-1][wx] not in '#W' and grid[wy+1][wx] not in '#W')
            if not (horizontal or vertical):
                grid[wy][wx]='.'  # safe opening, not an opaque fake window
    return '\n'.join(''.join(row) for row in grid)+'\n', (ex,ey),distances[(ex,ey)]

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--seed',type=int,required=True)
    parser.add_argument('--size',type=int,default=25)
    parser.add_argument('--out',type=Path,required=True)
    parser.add_argument('--theme',choices=('industrial','crypt','reactor','bunker'),default=None)
    args=parser.parse_args()
    level,exit_pos,distance=generate(args.seed,args.size)
    args.out.mkdir(parents=True,exist_ok=True)
    (args.out/'level.txt').write_text(level,encoding='utf-8')
    theme=args.theme or ('industrial','crypt','reactor','bunker')[args.seed % 4]
    manifest={'version':'0.99.0','theme':theme,'seed':args.seed,'size':args.size,'spawn':[1.5,1.5],'exit':exit_pos,'path_length':distance,'sha256':hashlib.sha256(level.encode()).hexdigest(),'game_id':f'retro-{args.seed}-{hashlib.sha256(level.encode()).hexdigest()[:8]}'}
    # Report measurable generated architecture, never invented room metadata.
    rows=level.splitlines()
    manifest['architecture']={
        'wall_tiles':sum(row.count('#') for row in rows),
        'window_aperture_tiles':sum(row.count('W') for row in rows),
        'outdoor_tiles':sum(row.count('O') for row in rows),
        'elevation_tiles':sum(sum(row.count(c) for c in 'rRsSC') for row in rows),
        'radius_safe_spawn_to_exit':collision_safe_route(rows,(1,1),exit_pos,.20),
        'building_style':'monumental nave with paired side chapels; connected primary wing',
    }
    (args.out/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8')
    print(manifest['game_id'])
def collision_safe_route(rows, start, goal, radius=0.20):
    """Conservative player-radius route through the tile map (including windows)."""
    from collections import deque
    from math import floor
    height=len(rows);width=len(rows[0]); blocked={'#','W'}
    def clear(x,y):
        if not (radius<=x<width-radius and radius<=y<height-radius):return False
        for ty in range(max(0,floor(y-radius)),min(height-1,floor(y+radius))+1):
            for tx in range(max(0,floor(x-radius)),min(width-1,floor(x+radius))+1):
                if rows[ty][tx] in blocked:
                    dx=x-max(tx,min(x,tx+1));dy=y-max(ty,min(y,ty+1))
                    if dx*dx+dy*dy<radius*radius+1e-10:return False
        return True
    q=deque([start]);visited={start}
    while q:
        x,y=q.popleft()
        if (x,y)==goal:return True
        for dx,dy in ((1,0),(-1,0),(0,1),(0,-1)):
            nxt=(x+dx,y+dy)
            if (0 <= nxt[0] < width and 0 <= nxt[1] < height and nxt not in visited
                    and clear(nxt[0]+.5,nxt[1]+.5)):
                visited.add(nxt);q.append(nxt)
    return False

if __name__=="__main__":main()
