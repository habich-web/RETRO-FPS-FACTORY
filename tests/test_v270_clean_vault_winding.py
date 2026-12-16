import pathlib, unittest
S=(pathlib.Path(__file__).resolve().parents[1]/"engine/src/sector_demo.cpp").read_text()
class VaultWinding(unittest.TestCase):
 def test_recalculate_after_sanitization(self):
  section=S[S.index('const char* vaultRoomFilter'):S.index('  int guard=0;',S.index('const char* vaultRoomFilter'))]
  self.assertIn('double cleanArea=0.',section)
  self.assertIn('sgn=cleanArea>0.?1.:-1.',section)
  self.assertLess(section.index('ids.erase(ids.begin()+k);removed=true'),section.index('double cleanArea=0.'))
if __name__=='__main__':unittest.main()
