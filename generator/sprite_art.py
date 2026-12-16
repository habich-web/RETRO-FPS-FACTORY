"""Recognizable, deterministic 64x64 chroma-keyed FPS sprite frames.

Pure Python; no Pillow, no new runtime dependency. RGB key (8,10,16) is
preserved for SDL's existing sprite transparency handling.
"""
from math import sin, pi

KEY=(8,10,16)
PALETTES={
 'drones':((65,140,180),(30,57,78),(140,230,242)),
 'sentinels':((102,165,124),(32,65,55),(225,218,118)),
 'cultists':((118,43,71),(43,25,46),(240,74,83)),
 'mutants':((102,154,59),(48,82,36),(240,194,81)),
 'raiders':((177,113,63),(69,48,42),(240,188,87)),
 'spectres':((123,98,172),(50,42,90),(207,175,255)),
}

def _canvas(w,h):return bytearray(bytes(KEY)*(w*h))
def _put(p,w,h,x,y,c):
 if 0<=x<w and 0<=y<h:
  i=(y*w+x)*3;p[i:i+3]=bytes(c)
def _rect(p,w,h,x0,y0,x1,y1,c):
 for y in range(max(0,y0),min(h,y1+1)):
  for x in range(max(0,x0),min(w,x1+1)):_put(p,w,h,x,y,c)
def _oval(p,w,h,cx,cy,rx,ry,c):
 for y in range(max(0,cy-ry),min(h,cy+ry+1)):
  for x in range(max(0,cx-rx),min(w,cx+rx+1)):
   if ((x-cx)/max(1,rx))**2+((y-cy)/max(1,ry))**2<=1:_put(p,w,h,x,y,c)
def _line(p,w,h,x0,y0,x1,y1,thick,c):
 steps=max(abs(x1-x0),abs(y1-y0),1)
 for j in range(steps+1):
  x=round(x0+(x1-x0)*j/steps);y=round(y0+(y1-y0)*j/steps)
  _rect(p,w,h,x-thick//2,y-thick//2,x+thick//2,y+thick//2,c)
def _shade(c,f):return tuple(min(255,max(0,round(v*f))) for v in c)



def _pixel(p,w,x,y):
 i=(y*w+x)*3
 return tuple(p[i:i+3])

def _finish(p,w,h,seed,frame,metal=False):
 """Lossless-resolution pixel-art finish: edge ink, directional light and
 seeded material texture. Transparent pixels remain chroma-keyed."""
 from random import Random
 rng=Random((seed & 0xffffffff) ^ (frame*0x9e3779b1) ^ (0x5bd1e995 if metal else 0))
 source=bytes(p)
 for y in range(1,h-1):
  for x in range(1,w-1):
   i=(y*w+x)*3; c=tuple(source[i:i+3])
   if c==KEY:continue
   neighbors=[tuple(source[((y+dy)*w+x+dx)*3:((y+dy)*w+x+dx)*3+3]) for dx,dy in ((-1,0),(1,0),(0,-1),(0,1))]
   if KEY in neighbors:
    # dark outline on the interior of the shape; avoid transparency halos
    if x>1 and y>1 and x<w-2 and y<h-2:
     p[i:i+3]=bytes(_shade(c,.51))
   elif (x+y+seed)%7==0 and rng.randrange(3)==0:
    p[i:i+3]=bytes(_shade(c,1.14 if (x+y)%2 else .85))
   elif x%11==2 and y%13==3 and metal:
    p[i:i+3]=bytes(_shade(c,1.22))

def _detail_enemy(p,faction,bob,frame,glow,primary,dark):
 """Finer readable details while keeping silhouettes and four poses."""
 if faction in ('drones','sentinels'):
  for x in (23,40):
   _rect(p,64,64,x,30+bob,x+1,35+bob,_shade(primary,1.35))
   _rect(p,64,64,x,37+bob,x+1,39+bob,dark)
  _rect(p,64,64,27,40+bob,37,41+bob,_shade(primary,.55))
  for x in (25,32,39):_rect(p,64,64,x,44+bob,x+1,46+bob,glow)
 elif faction=='cultists':
  _line(p,64,64,22,10+bob,17,24+bob,2,_shade(primary,1.3))
  _line(p,64,64,42,10+bob,47,24+bob,2,_shade(primary,.8))
  _rect(p,64,64,28,22+bob,36,23+bob,dark)
  for x in (26,37):_rect(p,64,64,x,31+bob,x+1,36+bob,glow)
 elif faction=='mutants':
  _line(p,64,64,18,10+bob,14,3+bob,3,(181,167,112))
  _line(p,64,64,46,10+bob,50,3+bob,3,(181,167,112))
  _rect(p,64,64,24,31+bob,40,33+bob,_shade(primary,.62))
  for x in (24,30,36):_rect(p,64,64,x,38+bob,x+2,40+bob,glow)
 elif faction=='raiders':
  _rect(p,64,64,24,10+bob,40,11+bob,_shade(primary,1.35))
  _rect(p,64,64,27,32+bob,37,35+bob,_shade(dark,1.4))
  _rect(p,64,64,29,36+bob,35,38+bob,glow)
  for x in (23,39):_rect(p,64,64,x,46+bob,x+2,48+bob,_shade(primary,1.25))
 elif faction=='spectres':
  _line(p,64,64,20,27+bob,15,39+bob,2,glow)
  _line(p,64,64,44,27+bob,49,39+bob,2,glow)
  for x,y in ((29,31),(36,38),(26,44),(38,49)):_rect(p,64,64,x,y,x+1,y+2,_shade(glow,.75))
 if frame==2:
  _line(p,64,64,50,31+bob,61,27+bob,2,(255,245,172))

def _detail_weapon(p,style,recoil,frame,col,light):
 # Mechanical vents, receiver screws, barrel ribs and an illuminated readout.
 for y in (24,28,32):_rect(p,64,64,29,y+recoil,35,y+recoil,_shade(col,.45))
 for x in (23,40):
  _rect(p,64,64,x,42+recoil,x+1,43+recoil,light)
  _rect(p,64,64,x,52+recoil,x+1,53+recoil,_shade(col,.6))
 _rect(p,64,64,27,48+recoil,37,49+recoil,_shade(col,1.25))
 if style in ('pulse','plasma','arc'):
  _rect(p,64,64,29,35+recoil,35,38+recoil,light)
 elif style=='precision':
  _line(p,64,64,24,22+recoil,40,22+recoil,2,light)
 else:
  for x in (27,32,37):_rect(p,64,64,x,39+recoil,x,43+recoil,(165,161,151))
 if frame:
  _line(p,64,64,21,8,15,4,2,(255,204,92))
  _line(p,64,64,43,8,49,4,2,(255,204,92))

def _variant(seed, salt, count):
 """Stable, platform-independent visual design choices."""
 x=(int(seed)&0xffffffff) ^ (salt*0x9e3779b9)
 x=(x^(x>>16))*0x7feb352d & 0xffffffff
 x=(x^(x>>15))*0x846ca68b & 0xffffffff
 return ((x^(x>>16))&0xffffffff)%count

def _enemy_armor(p, seed, faction, bob, frame, primary, dark, glow):
 """Seeded silhouette and surface modules shared by every animation frame."""
 helm=_variant(seed,11,4); shoulder=_variant(seed,13,4)
 plating=_variant(seed,17,4); emblem=_variant(seed,19,4)
 if faction=='spectres':
  if helm==0:
   for x in (22,42):_line(p,64,64,x,12+bob,x+(-7 if x<32 else 7),2+bob,3,glow)
  elif helm==1:_line(p,64,64,24,8+bob,32,0+bob,3,primary);_line(p,64,64,40,8+bob,32,0+bob,3,primary)
  elif helm==2:_oval(p,64,64,32,6+bob,7,3,_shade(primary,1.4))
  else:_line(p,64,64,18,15+bob,12,26+bob,3,primary);_line(p,64,64,46,15+bob,52,26+bob,3,primary)
  return
 if shoulder==0:
  for x in (15,49):_oval(p,64,64,x,26+bob,9,5,_shade(primary,1.25))
 elif shoulder==1:
  for x in (14,50):_rect(p,64,64,x-6,22+bob,x+6,28+bob,dark);_rect(p,64,64,x-4,22+bob,x+4,23+bob,glow)
 elif shoulder==2:
  for x in (15,49):_line(p,64,64,x,28+bob,x+(-6 if x<32 else 6),18+bob,5,_shade(primary,1.3))
 else:
  for x in (16,48):_oval(p,64,64,x,27+bob,6,9,_shade(dark,1.3))
 if helm==0:
  _rect(p,64,64,21,7+bob,43,11+bob,_shade(primary,1.35))
 elif helm==1:
  for x in (23,41):_line(p,64,64,x,11+bob,x+(-5 if x<32 else 5),1+bob,3,dark)
 elif helm==2:
  _rect(p,64,64,22,12+bob,42,17+bob,dark)
  _rect(p,64,64,25,14+bob,39,15+bob,glow)
 else:
  _line(p,64,64,32,9+bob,32,1+bob,5,_shade(primary,1.4))
 if plating==0:
  _line(p,64,64,24,29+bob,40,39+bob,3,_shade(primary,1.4))
  _line(p,64,64,40,29+bob,24,39+bob,3,_shade(primary,1.4))
 elif plating==1:
  for x in (24,31,38):_rect(p,64,64,x,29+bob,x+3,38+bob,_shade(primary,1.25))
 elif plating==2:
  _oval(p,64,64,32,34+bob,9,7,_shade(primary,1.3))
 else:
  for y in (30,34,38):_rect(p,64,64,24,y+bob,40,y+1+bob,_shade(primary,1.3))
 if emblem==0:_oval(p,64,64,32,33+bob,3,3,glow)
 elif emblem==1:_line(p,64,64,32,30+bob,32,37+bob,2,glow)
 elif emblem==2:_rect(p,64,64,28,32+bob,36,34+bob,glow)
 else:
  for x in (28,36):_rect(p,64,64,x,32+bob,x+1,35+bob,glow)
 for x in (24,40):_rect(p,64,64,x-3,48,x+3,50,_shade(primary,1.2))

def _weapon_modules(p, seed, style, recoil, frame, col, dark, light):
 """Reproducible modular gun profiles: muzzle, receiver, fins, sights."""
 barrel=_variant(seed,31,4); fins=_variant(seed,37,4)
 sight=_variant(seed,41,4); receiver=_variant(seed,43,4)
 if barrel==0:
  for x in (26,38):_rect(p,64,64,x-3,12+recoil,x+3,29+recoil,dark);_rect(p,64,64,x-1,14+recoil,x+1,22+recoil,light)
 elif barrel==1:
  _rect(p,64,64,24,19+recoil,40,27+recoil,_shade(col,.6))
  for x in (25,39):_line(p,64,64,x,21+recoil,x,10+recoil,3,light)
 elif barrel==2:
  _rect(p,64,64,29,6+recoil,35,28+recoil,_shade(col,1.2))
  for y in (11,17,23):_rect(p,64,64,25,y+recoil,39,y+2+recoil,dark)
 else:
  _oval(p,64,64,32,18+recoil,10,7,dark)
  _oval(p,64,64,32,17+recoil,5,4,light)
 if fins==0:
  for x in (18,46):_line(p,64,64,x,40+recoil,x+(-9 if x<32 else 9),30+recoil,4,col)
 elif fins==1:
  for x in (20,44):_rect(p,64,64,x-4,38+recoil,x+4,51+recoil,_shade(col,.7))
 elif fins==2:
  for x in (18,46):_line(p,64,64,x,54+recoil,x+(-4 if x<32 else 4),37+recoil,4,light)
 else:
  for x in (20,44):_oval(p,64,64,x,46+recoil,5,9,dark)
 if sight==0:_rect(p,64,64,30,5+recoil,34,10+recoil,light)
 elif sight==1:
  _rect(p,64,64,25,7+recoil,39,9+recoil,dark);_rect(p,64,64,30,5+recoil,34,7+recoil,light)
 elif sight==2:_line(p,64,64,26,10+recoil,38,10+recoil,2,light)
 else:_oval(p,64,64,32,9+recoil,3,3,light)
 if receiver==0:
  for x in (24,40):_rect(p,64,64,x-2,45+recoil,x+2,56+recoil,light)
 elif receiver==1:
  for y in (43,49,55):_rect(p,64,64,22,y+recoil,42,y+1+recoil,_shade(col,1.35))
 elif receiver==2:_oval(p,64,64,32,48+recoil,8,7,light)
 else:
  for x in (25,31,37):_rect(p,64,64,x,44+recoil,x+2,55+recoil,_shade(col,.55))
def enemy_sheet(seed,faction):
 primary,dark,glow=PALETTES[faction]
 sheet=_canvas(256,64)
 for frame in range(4):
  p=_canvas(64,64);bob=(0,1,-1,1)[frame]
  swing=(0,-5,0,5)[frame]
  # Legs, shoes, torso, and articulated arms are distinct in all four poses.
  if faction=='spectres':
   for y in range(20+bob,59):
    radius=max(2,17-(y-20)//4)
    _oval(p,64,64,32,y,radius,1,_shade(primary,1.05 if y%6<3 else .76))
   _oval(p,64,64,32,15+bob,12,12,primary)
   _oval(p,64,64,32,15+bob,8,7,dark)
   _line(p,64,64,20,28,11+swing,42,5,primary)
   _line(p,64,64,44,28,53-swing,42,5,primary)
  else:
   _line(p,64,64,26,42,23+swing,56,8,dark)
   _line(p,64,64,38,42,41-swing,56,8,dark)
   _rect(p,64,64,16+swing,55,28+swing,59,_shade(dark,.7))
   _rect(p,64,64,36-swing,55,48-swing,59,_shade(dark,.7))
   _oval(p,64,64,32,34+bob,16,17,dark)
   _rect(p,64,64,20,25+bob,44,43+bob,primary)
   _rect(p,64,64,24,29+bob,40,38+bob,_shade(primary,.8))
   _line(p,64,64,19,27+bob,12+swing,42+bob,7,primary)
   _line(p,64,64,45,27+bob,52-swing,42+bob,7,primary)
   _oval(p,64,64,12+swing,43+bob,4,4,dark)
   _oval(p,64,64,52-swing,43+bob,4,4,dark)
   _oval(p,64,64,32,16+bob,12,11,dark)
   _oval(p,64,64,32,16+bob,9,9,primary)
  if faction=='drones':
   _rect(p,64,64,22,12+bob,42,18+bob,dark)
   _rect(p,64,64,24,14+bob,40,17+bob,glow)
   _rect(p,64,64,29,29+bob,35,35+bob,glow)
   for x in (18,45):_rect(p,64,64,x,25+bob,x+2,35+bob,glow)
  elif faction=='sentinels':
   _rect(p,64,64,22,13+bob,42,19+bob,dark)
   for x in (26,37):_rect(p,64,64,x,15+bob,x+2,17+bob,glow)
   _rect(p,64,64,29,30+bob,35,37+bob,glow)
   _line(p,64,64,32,5+bob,32,0,3,glow)
  elif faction=='cultists':
   _oval(p,64,64,32,13+bob,14,13,dark)
   _oval(p,64,64,32,17+bob,8,8,_shade(primary,.7))
   for x in (28,36):_rect(p,64,64,x,17+bob,x+1,19+bob,glow)
   _line(p,64,64,32,28+bob,32,40+bob,4,glow)
   _line(p,64,64,32,40+bob,27,34+bob,3,glow)
  elif faction=='mutants':
   _oval(p,64,64,32,15+bob,14,11,primary)
   _oval(p,64,64,22,11+bob,5,7,dark)
   _oval(p,64,64,42,11+bob,5,7,dark)
   for x in (26,38):_rect(p,64,64,x,16+bob,x+2,18+bob,glow)
   _rect(p,64,64,27,23+bob,37,25+bob,dark)
   for x in (29,34):_rect(p,64,64,x,24+bob,x+1,27+bob,(229,219,172))
  elif faction=='raiders':
   _rect(p,64,64,20,8+bob,44,13+bob,dark)
   _rect(p,64,64,25,13+bob,39,19+bob,_shade(primary,.6))
   _rect(p,64,64,26,16+bob,38,17+bob,glow)
   _line(p,64,64,45,31+bob,55,30+bob,5,dark)
   _rect(p,64,64,49,26+bob,60,30+bob,primary)
  else: # spectres: recognizable hood and glowing face
   _oval(p,64,64,32,18+bob,9,9,dark)
   for x in (27,37):_rect(p,64,64,x,17+bob,x+2,20+bob,glow)
   _line(p,64,64,31,24+bob,33,27+bob,2,glow)
  # Attack frame has a visible projectile flash, but never a solid rectangle.
  if frame==2:
   _oval(p,64,64,54,31+bob,5,5,glow)
   _line(p,64,64,54,21+bob,54,41+bob,2,glow)
  _detail_enemy(p,faction,bob,frame,glow,primary,dark)
  _enemy_armor(p,seed,faction,bob,frame,primary,dark,glow)
  _finish(p,64,64,seed,frame,metal=faction in ('drones','sentinels'))
  for y in range(64):
   src=y*64*3;dst=(y*256+frame*64)*3
   sheet[dst:dst+64*3]=p[src:src+64*3]
 return sheet

def weapon_sheet(seed,style):
 colors={'pulse':(69,140,222),'kinetic':(174,116,66),'arc':(165,87,211),
         'plasma':(55,186,200),'precision':(104,191,140)}
 col=colors[style];dark=(29,35,46);light=_shade(col,1.4)
 sheet=_canvas(128,64)
 for frame in range(2):
  p=_canvas(64,64);recoil=4 if frame else 0
  # Viewmodel silhouette: two hands, receiver, barrel, sight, muzzle.
  _oval(p,64,64,15,55,12,9,(115,88,70))
  _oval(p,64,64,49,55,12,9,(115,88,70))
  _rect(p,64,64,17,36+recoil,47,63,dark)
  _rect(p,64,64,21,38+recoil,43,57,col)
  _rect(p,64,64,25,18+recoil,39,43+recoil,dark)
  _rect(p,64,64,28,15+recoil,36,36+recoil,_shade(col,.75))
  _rect(p,64,64,30,9+recoil,34,24+recoil,dark)
  _rect(p,64,64,31,12+recoil,33,18+recoil,light)
  for y in (42,47,52):_rect(p,64,64,23,y+recoil,41,y+recoil,light)
  if style=='kinetic':
   _rect(p,64,64,20,39+recoil,44,46+recoil,(98,97,99))
   _rect(p,64,64,26,25+recoil,38,30+recoil,(135,132,129))
  elif style=='precision':
   _rect(p,64,64,24,22+recoil,40,27+recoil,dark)
   _rect(p,64,64,28,23+recoil,36,25+recoil,light)
  else:
   _rect(p,64,64,26,31+recoil,38,34+recoil,light)
  if frame:
   _oval(p,64,64,32,10,9,8,(255,185,58))
   _oval(p,64,64,32,8,4,6,(255,244,165))
   _line(p,64,64,32,0,32,18,2,(255,232,130))
  _detail_weapon(p,style,recoil,frame,col,light)
  _weapon_modules(p,seed,style,recoil,frame,col,dark,light)
  _finish(p,64,64,seed,frame,metal=True)
  for y in range(64):
   src=y*64*3;dst=(y*128+frame*64)*3
   sheet[dst:dst+64*3]=p[src:src+64*3]
 return sheet
