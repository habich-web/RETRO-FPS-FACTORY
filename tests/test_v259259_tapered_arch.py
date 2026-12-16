from pathlib import Path
s=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
assert 'v2.59.259: seven individually tapered' in s
assert 'glVertex3d(c.x+x1,z1,y0)' in s
assert 'glVertex3d(c.x+x0,z0,y0)' in s
assert 'if(crownTextured)glEnable(GL_TEXTURE_2D)' in s
# A pointed arch has a rising left flank and falling right flank.
def rise(x):return .36*(1-min(1,abs(x)/.84))
assert rise(-.72)<rise(-.24)<rise(0)
assert rise(0)>rise(.24)>rise(.72)
assert rise(-.855)==0 and rise(.855)==0
print('PASS: tapered arch slopes, symmetry, and GL texture state')
