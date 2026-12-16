from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def test_support_variants_mutually_exclusive():
 s=(ROOT/'engine/src/sector_demo.cpp').read_text()
 b=s.split('// v2.129: choose one coherent structural support composition per bay.')[1].split('// v2.118: paired carved tracery transoms')[0]
 for token in ('const bool majorVaultLoadPath','const bool flyingArchReturns = !majorVaultLoadPath','const bool shoulderLattice = !majorVaultLoadPath && !flyingArchReturns','if(!majorVaultLoadPath && !flyingArchReturns && !shoulderLattice','if(shoulderLattice)','if(flyingArchReturns)','if(majorVaultLoadPath)'):
  assert token in b
 assert b.count('if(majorVaultLoadPath)')==1
