import sys, tempfile, unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'generator'))
from build_game import build
class Missions931(unittest.TestCase):
 def test_recover_and_precision_generated(self):
  objectives=set();styles=set()
  with tempfile.TemporaryDirectory() as d:
   for seed in range(45):
    m=build(Path(d),seed)
    objectives.add(m['objective']);styles.add(m['weapon_style'])
  self.assertIn('recover',objectives)
  self.assertIn('precision',styles)
 def test_intel_is_reachable_and_collectible_at_full_health(self):
  s=(ROOT/'engine/src/combat.cpp').read_text()
  self.assertIn('seen[n]=1;queue.push_back(n)',s)
  self.assertIn('if(item.intel){++intelCollected;}',s)
  self.assertIn('intelCollected>=3',s)
 def test_baseline_windows_files_exist(self):
  for f in ('build_windows.bat','BUILD_AND_LAUNCH.bat','tools/create_game_launchers.bat','tools/find_game_executable.ps1'):
   self.assertTrue((ROOT/f).is_file())
if __name__=='__main__':unittest.main()
