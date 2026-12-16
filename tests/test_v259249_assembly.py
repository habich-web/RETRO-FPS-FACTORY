from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class AssemblySourceTests(unittest.TestCase):
 def test_native_assembly_and_atomic_guard(self):
  source=(ROOT/'engine/src/sector_demo.cpp').read_text()
  for token in ('assemblySafe','architecture::invalidOverlap(piece,existing,.20)','if(assemblySafe){','archBottom','attachment=static_cast<unsigned>(ri)+1u'):
   self.assertIn(token,source)
 def test_release_version(self):
  self.assertEqual((ROOT/'VERSION').read_text().strip(),'2.59.249')
if __name__=='__main__':unittest.main()
