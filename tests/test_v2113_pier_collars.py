from pathlib import Path
S=(Path(__file__).resolve().parents[1]/'engine/src/sector_demo.cpp').read_text()
def test_collars_bounded_to_tall_piers():
 assert 'v2.113: paired structural collars' in S
 assert 'if(shaftHigh-shaftLow>1.65)' in S
 assert 'for(int collar=0;collar<2;++collar)' in S
 assert 'const double z=shaftLow+(shaftHigh-shaftLow)' in S
def test_base_relief_bounded():
 assert 'v2.113: broad chamfered plinth relief' in S
 assert 'if(shaftHigh-shaftLow>.95)' in S
 assert 'shaftLow+.21' in S
def test_earlier_details_retained():
 for phrase in ('v2.112: three raised','v2.112: paired carved leaf diamonds','v2.111: A pair of concentric','v2.110: Raised keystone'):
  assert phrase in S
