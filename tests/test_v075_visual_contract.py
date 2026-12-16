import pathlib, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class VisualContract(unittest.TestCase):
 def test_weapon_feedback(self):
  s=(ROOT/'engine/src/renderer.cpp').read_text()
  for token in ('weaponKick','weaponFlash','hitFlash','ammoFraction','deathTime'): self.assertIn(token,s)
 def test_decay(self):
  s=(ROOT/'engine/src/combat.cpp').read_text()
  for token in ('weaponFlash-dt','weaponKick-dt','hitFlash-dt','deathTime+dt'): self.assertIn(token,s)
 def test_build_preserved(self):
  assert (ROOT/'build_windows.bat').exists()
if __name__=='__main__':unittest.main()
