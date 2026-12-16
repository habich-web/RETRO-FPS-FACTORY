from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class GeometryRegression(unittest.TestCase):
 def test_change(self):
  s=(ROOT/'tools/quality_gate.py').read_text()
  self.assertIn('architecture_known_visual_defects',s,'visual blockers must remain explicit')
if __name__=="__main__":unittest.main()
