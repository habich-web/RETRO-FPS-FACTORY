import pathlib,unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class AIContract(unittest.TestCase):
 def test_enemy_update_and_visibility(self):
  s=(ROOT/'engine/src/combat.cpp').read_text();self.assertIn('Combat::update',s);self.assertIn('if(!visible){',s);self.assertIn('if(visible&&dist>2.0',s)
 def test_runtime_calls_update(self):
  self.assertIn('combat.update(world,player,dt)',(ROOT/'engine/src/main.cpp').read_text())
 def test_ai_suite_registered(self):
  self.assertIn('add_test(NAME enemy_ai_tests', (ROOT/'CMakeLists.txt').read_text())
if __name__=='__main__':unittest.main()
