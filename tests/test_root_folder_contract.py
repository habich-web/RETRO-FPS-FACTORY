import sys, tempfile, unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
from root_folder_contract import inspect,ALLOWED_FILES,ALLOWED_DIRS
class RootContractTests(unittest.TestCase):
 def test_real_root(self):
  self.assertEqual(inspect(ROOT),[])
 def test_required_entries(self):
  self.assertTrue(all((ROOT/f).is_file() for f in ALLOWED_FILES))
  self.assertTrue(all((ROOT/d).is_dir() for d in ALLOWED_DIRS if d not in ('dist','.engine_state')))
 def test_unknown_is_reported_not_deleted(self):
  with tempfile.TemporaryDirectory() as tmp:
   p=Path(tmp)/'README.md';p.write_text('user content')
   self.assertEqual(inspect(Path(tmp)),['README.md'])
   self.assertEqual(p.read_text(),'user content')
 def test_docs_in_correct_place(self):
  self.assertTrue((ROOT/'docs/README.md').is_file())
  self.assertTrue((ROOT/'docs/RELEASE_NOTES_v2_57_1.md').is_file())
if __name__=='__main__':unittest.main()
