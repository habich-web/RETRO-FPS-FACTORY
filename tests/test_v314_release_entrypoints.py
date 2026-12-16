from pathlib import Path
import unittest, subprocess, sys
ROOT=Path(__file__).resolve().parents[1]
class ReleaseEntrypoints(unittest.TestCase):
    def test_windows_build_entrypoint(self):
        self.assertTrue((ROOT/'tools/build_msvc_cmd.bat').is_file())
        self.assertIn('architectural_integrity_gate.py',(ROOT/'tools/build_msvc_cmd.bat').read_text())
    def test_capture_invocation(self):
        self.assertIn('tools\\build_msvc_cmd.bat',(ROOT/'CAPTURE_AND_SEND.bat').read_text())
    def test_clean_root(self):
        from importlib.util import spec_from_file_location,module_from_spec
        spec=spec_from_file_location('contract',ROOT/'tools/root_folder_contract.py'); m=module_from_spec(spec); spec.loader.exec_module(m)
        self.assertEqual([],m.inspect())
    def test_package_preflight(self):
        p=subprocess.run([sys.executable,str(ROOT/'tools/verify_release_package.py')],capture_output=True,text=True)
        self.assertEqual(0,p.returncode,p.stdout+p.stderr)
if __name__=='__main__': unittest.main()
