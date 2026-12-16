"""Regression: Windows cache write locks must not prevent A/B evidence capture."""
import importlib.util, tempfile, unittest
from pathlib import Path
from unittest.mock import patch

ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('self_maintenance',ROOT/'tools/self_maintenance.py')
m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)

class CacheResilience(unittest.TestCase):
 def setUp(self):
  self.tmp=tempfile.TemporaryDirectory();self.addCleanup(self.tmp.cleanup)
  self.state=Path(self.tmp.name)
  self.p1=patch.object(m,'STATE',self.state);self.p2=patch.object(m,'HISTORY',self.state/'test_history.json')
  self.p1.start();self.p2.start();self.addCleanup(self.p1.stop);self.addCleanup(self.p2.stop)
 def test_normal_store_and_previous(self):
  m.store('test:a','fingerprint','PASS')
  self.assertTrue(m.previous('test:a','fingerprint'))
 def test_transient_replace_lock_retries(self):
  real=m.os.replace; attempts=[0]
  def flaky(a,b):
   attempts[0]+=1
   if attempts[0]<3:raise PermissionError(13,'simulated lock')
   return real(a,b)
  with patch.object(m.os,'replace',side_effect=flaky),patch.object(m.time,'sleep'):
   self.assertTrue(m.save({'schema':1,'tests':{}}))
  self.assertEqual(attempts[0],3)
 def test_persistent_lock_does_not_abort(self):
  with patch.object(m.os,'replace',side_effect=PermissionError(13,'simulated lock')),patch.object(m.time,'sleep'):
   self.assertFalse(m.save({'schema':1,'tests':{}}))
  self.assertFalse(list(self.state.glob('test_history_*.tmp')))
 def test_malformed_cache_is_miss(self):
  m.HISTORY.write_text('{"schema":1,"tests":null}')
  self.assertFalse(m.previous('test:a','fingerprint'))

if __name__=='__main__':unittest.main()
