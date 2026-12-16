"""Dependency-free 64x64 seeded, theme-aware retro FPS material painter.
Each variant has an independently recognizable structure, not just a palette.
"""
import random

MATERIAL_PATTERNS = {
 'industrial': ('riveted_plates','pipework','ventilation'),
 'crypt': ('staggered_bricks','carved_arch','cracked_stone'),
 'reactor': ('circuit_board','reactor_core','warning_panels'),
 'bunker': ('concrete_blocks','reinforced_door','utility_cabinets'),
}
BASE = {'industrial':(94,111,125),'crypt':(106,90,89),
        'reactor':(56,112,113),'bunker':(112,105,85)}

def material_pixels(seed,theme,kind,variant):
    if theme not in MATERIAL_PATTERNS: raise ValueError('Unknown environment theme')
    if kind not in ('wall','floor','ceiling') or variant not in (0,1,2): raise ValueError('Invalid material slot')
    rng=random.Random(seed ^ (variant*0x9e3779b1) ^ {'wall':71,'floor':83,'ceiling':97}[kind] ^ sum(map(ord,theme)))
    base=BASE[theme]
    if kind=='floor': base=tuple(int(v*.70) for v in base)
    if kind=='ceiling': base=tuple(int(v*.58) for v in base)
    data=bytearray(64*64*3)
    def px(x,y,color):
        if 0<=x<64 and 0<=y<64:
            i=(y*64+x)*3
            data[i:i+3]=bytes(max(0,min(255,int(c))) for c in color)
    def rect(x0,y0,x1,y1,c):
        for yy in range(max(0,y0),min(64,y1)):
            for xx in range(max(0,x0),min(64,x1)):px(xx,yy,c)
    def line(x0,y0,x1,y1,c):
        steps=max(abs(x1-x0),abs(y1-y0),1)
        for i in range(steps+1):px(x0+(x1-x0)*i//steps,y0+(y1-y0)*i//steps,c)
    for y in range(64):
        for x in range(64):
            grain=rng.randrange(-12,13)+((x*7+y*3)%7)-3
            px(x,y,tuple(v+grain for v in base))
    def dark(v=36):return tuple(max(0,c-v) for c in base)
    def light(v=35):return tuple(min(255,c+v) for c in base)
    def accent():return (48,207,215) if theme=='reactor' else (197,154,71) if theme=='industrial' else (143,108,92) if theme=='crypt' else (191,162,73)
    # Floors and ceilings have different spatial structure from walls.
    if kind=='floor':
        size=(16,24,32)[variant]
        for k in range(0,65,size):
            line(k,0,k,63,dark(29));line(0,k,63,k,dark(29))
        for y in range(size//2,64,size):
            for x in range(size//2,64,size):rect(x-1,y-1,x+1,y+1,light(24))
        if variant==2:
            for x in range(0,64,8):line(x,0,(x+30)%64,63,dark(12))
        # Distinct theme-specific floor features; each pattern remains fully opaque.
        if theme=='industrial':
            for y in (6,38):
                for x in range(4,60,8):
                    rect(x,y,x+3,y+2,light(39))
            if variant==1:
                for y in range(12,56,8):rect(28,y,36,y+3,dark(53))
        elif theme=='crypt':
            for k in range(9):
                x=rng.randrange(4,59);y=rng.randrange(4,59)
                line(x,y,x+rng.randrange(-5,6),y+rng.randrange(-4,5),dark(37))
            if variant==2:
                for x in (12,51):line(x,10,x,54,light(20))
        elif theme=='reactor':
            for x in range(7,64,16):
                rect(x,5,x+3,59,accent())
                for y in range(8,60,12):rect(x-2,y,x+5,y+2,light(36))
        else:
            for y in (10,53):
                for x in range(4,60,12):rect(x,y,x+7,y+2,accent() if variant==2 else dark(41))
        return data
    if kind=='ceiling':
        for y in range(0,64,32):
            for x in range(0,64,32):
                rect(x+2,y+2,x+30,y+30,dark(12));rect(x+4,y+4,x+28,y+28,light(8))
                if variant==1:rect(x+12,y+8,x+20,y+24,accent())
                if variant==2:
                    for k in range(8,25,5):line(x+k,y+6,x+k,y+26,dark(48))
                if theme=='industrial':
                    for q in (6,25):rect(x+q,y+6,x+q+2,y+25,dark(55))
                elif theme=='crypt':
                    for q in (9,23):line(x+q,y+7,x+q-4,y+25,dark(48))
                elif theme=='reactor':
                    rect(x+11,y+11,x+21,y+21,accent())
                    rect(x+13,y+13,x+19,y+19,light(64))
                else:
                    for q in (8,22):rect(x+q,y+6,x+q+3,y+26,dark(56))
        return data
    pattern=MATERIAL_PATTERNS[theme][variant]
    if pattern in ('riveted_plates','warning_panels','concrete_blocks'):
        size=32 if pattern!='warning_panels' else 16
        for y in range(0,64,size):
            for x in range(0,64,size):
                rect(x,y,x+size, y+2,dark(46));rect(x,y,x+2,y+size,dark(44))
                line(x+3,y+3,x+size-3,y+3,light(22))
                for xx in (x+5,x+size-6):
                    for yy in (y+5,y+size-6):rect(xx,yy,xx+2,yy+2,light(47))
                if pattern=='warning_panels':
                    for q in range(3,size-2,6):line(x+q,y+size-6,x+q+4,y+size-2,accent())
                if pattern=='concrete_blocks':
                    for q in range(4,size-4,9):line(x+q,y+10,x+q+4,y+15,dark(30))
    elif pattern in ('pipework','reactor_core','reinforced_door'):
        rect(0,0,64,5,dark(55));rect(0,59,64,64,dark(55))
        for x in (8,26,44):
            rect(x,0,x+10,64,dark(32));rect(x+2,0,x+7,64,light(24))
            for y in (10,32,54):rect(x-2,y,x+12,y+3,dark(65));rect(x+1,y,x+4,y+2,light(52))
        if pattern=='reactor_core':
            rect(20,12,44,52,dark(62));rect(23,15,41,49,accent())
            for y in range(18,49,6):rect(25,y,39,y+2,light(63))
        if pattern=='reinforced_door':
            rect(16,5,48,59,dark(47));rect(20,9,44,55,light(8))
            for y in range(13,55,9):line(21,y,43,y,dark(28))
    elif pattern in ('ventilation','carved_arch','utility_cabinets'):
        rect(4,5,60,59,dark(53));rect(7,8,57,56,light(16))
        if pattern=='ventilation':
            for y in range(13,53,5):rect(10,y,54,y+3,dark(76));line(10,y,53,y,light(28))
            for x in (7,56):rect(x,8,x+2,56,light(37))
        elif pattern=='carved_arch':
            for x in range(12,52):
                top=13+int(19*((x-32)/20)**2)
                for y in range(top,55):px(x,y,dark(65) if (x+y)%9 else dark(42))
            for y in (39,48):line(11,y,52,y,light(14))
        else:
            for x in (11,29,47):
                rect(x,13,x+14,52,dark(46));rect(x+2,15,x+12,49,light(11))
                rect(x+10,32,x+12,36,accent())
    elif pattern in ('staggered_bricks','cracked_stone','circuit_board'):
        if pattern=='circuit_board':
            for k in range(7):
                x=(k*13+7)%64;y=(k*19+5)%64
                line(x,0,x,y,accent());line(x,y,(x+23)%64,y,accent())
                rect(x-2,y-2,x+3,y+3,dark(54));rect(x,y,x+2,y+2,light(65))
            for x in range(10,64,22):rect(x,24,x+13,40,dark(57));rect(x+3,27,x+10,37,light(17))
        else:
            for y in range(0,64,16):
                line(0,y,63,y,dark(53));offset=16 if y//16%2 else 0
                for x in range(-offset,65,32):
                    line(x,y,x,y+15,dark(55));line(x+2,y+2,x+28,y+2,light(17))
            if pattern=='cracked_stone':
                for k in range(14):
                    x=rng.randrange(64);y=rng.randrange(64)
                    line(x,y,x+rng.randrange(-9,10),y+rng.randrange(4,13),dark(58))
    # v0.30.0: architectural panel composition. The three motifs are intentionally
    # geometric (rather than palette-only changes) and deterministic per seed.
    if kind == 'wall':
        accent_color = accent()
        motif_choice = rng.randrange(4)
        if motif_choice == 0:  # recessed gothic/industrial vertical bay
            for x in (4, 59):
                rect(x, 5, x+2, 59, dark(62))
                line(x+2, 7, x+2, 56, light(30))
            rect(11, 9, 53, 13, dark(50))
            line(13, 9, 51, 9, light(47))
            for x in (15, 47):
                rect(x, 16, x+2, 49, dark(43))
        elif motif_choice == 1:  # stacked relief and recessed center
            rect(8, 8, 56, 56, dark(26))
            rect(11, 11, 53, 53, light(12))
            for y in (16, 48):
                rect(13, y, 51, y+3, dark(56))
                line(14, y+3, 49, y+3, light(36))
            rect(26, 23, 38, 41, dark(48))
            rect(29, 26, 35, 38, accent_color)
        elif motif_choice == 2:  # transverse braces and riveted seams
            for y in (12, 31, 50):
                rect(3, y, 61, y+4, dark(46))
                line(4, y, 59, y, light(48))
                for x in (8, 30, 53):
                    rect(x, y+1, x+2, y+3, accent_color)
            for x in (6, 57):
                rect(x, 4, x+2, 60, dark(42))
        else:  # illuminated or carved ornamental niche
            rect(18, 7, 46, 57, dark(49))
            rect(21, 10, 43, 54, light(16))
            for x in range(23, 42):
                top = 13 + ((x-32)*(x-32))//12
                if top < 51:
                    line(x, top, x, 51, dark(58))
            for y in (17, 45):
                rect(29, y, 35, y+2, accent_color)
    # v0.30 procedural material finish: directional edge highlights,
    # recessed seams, oxidation and distinct seeded accent chips. Pixel
    # geometry is reproducible and bounded; no external dependencies.
    for k in range(24):
        x=rng.randrange(3,60); y=rng.randrange(3,60)
        length=rng.randrange(2,8)
        if theme=='crypt':
            for t in range(length):px(x+t,y+t//2,dark(30+t*2))
        elif theme=='industrial':
            for t in range(length):px(x+t,y,light(24) if t==0 else dark(20))
        elif theme=='reactor':
            if k%4==0:
                rect(x,y,x+2,y+3,accent())
            else:
                for t in range(length):px(x,y+t,dark(26))
        else:
            for t in range(length):px(x+t,y,dark(20+t*2))
    # Stable local trim makes variants structurally distinct, not recolors.
    if variant==0:
        for y in (7,55):
            line(3,y,60,y,light(24))
    elif variant==1:
        for x in (7,55):
            line(x,4,x,59,dark(35))
    else:
        for x in (13,50):
            for y in (13,50):rect(x,y,x+2,y+2,accent())
    # Seeded wear gives detail while leaving large motifs readable.
    for k in range(45):
        x=rng.randrange(64);y=rng.randrange(64)
        px(x,y,dark(rng.randrange(10,35)))
    return data
