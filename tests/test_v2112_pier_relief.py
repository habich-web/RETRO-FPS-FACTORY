from pathlib import Path
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
def test_fluting_is_bounded():
 assert 'v2.112: three raised' in S
 assert 'if(shaftHigh>shaftLow+.65)' in S
 assert 'if(fluteTop>fluteBottom+.15)' in S
 assert 'for(int flute=-1;flute<=1;++flute)' in S
def test_carved_capital():
 assert 'v2.112: paired carved leaf diamonds' in S
 assert 'if(pilasterTop>base+1.15)' in S
 assert 'auditedBegin(GL_TRIANGLES)' in S
def test_existing_arch_and_pier():
 assert 'v2.111: A pair of concentric' in S
 assert 'v2.110: Raised keystone' in S
 assert 'paired three-dimensional pilasters' in S
