"""Non-destructive root policy regression tests."""
from pathlib import Path
import subprocess, sys, tempfile, shutil, unittest
ROOT=Path(__file__).resolve().parents[1]
SCRIPT=ROOT/'tools/check_root_layout.py'
class RootLayoutTests(unittest.TestCase):
    def test_current_project(self):
        p=subprocess.run([sys.executable,str(SCRIPT)],capture_output=True,text=True)
        self.assertEqual(p.returncode,0,p.stdout+p.stderr)
    def test_quality_gate_integration(self):
        s=(ROOT/'tools/quality_gate.py').read_text(encoding='utf-8')
        self.assertIn('record("root_layout"',s)
        self.assertIn('test_v25920_root_layout.py',s)
    def test_unexpected_file_reported_not_deleted(self):
        # Recreate the layout checker in an isolated project root.
        with tempfile.TemporaryDirectory() as d:
            base=Path(d);(base/'tools').mkdir()
            shutil.copy2(SCRIPT,base/'tools/check_root_layout.py')
            extra=base/'unexpected.log';extra.write_text('keep me')
            p=subprocess.run([sys.executable,str(base/'tools/check_root_layout.py')],capture_output=True,text=True)
            self.assertNotEqual(p.returncode,0)
            self.assertIn('unexpected.log',p.stdout)
            self.assertEqual(extra.read_text(),'keep me')
if __name__=='__main__': unittest.main()
