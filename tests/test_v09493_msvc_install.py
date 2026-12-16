import pathlib, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class MSVCInstallerContract(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.setup=(ROOT/'tools/install_msvc_if_missing.ps1').read_text()
        cls.build=(ROOT/'tools/build_msvc.ps1').read_text()
    def test_official_url(self): self.assertIn('https://aka.ms/vs/17/release/vs_BuildTools.exe',self.setup)
    def test_explicit_consent(self): self.assertIn('Read-Host',self.setup); self.assertIn("-cne 'YES'",self.setup)
    def test_authenticode(self): self.assertIn('Get-AuthenticodeSignature',self.setup); self.assertIn('Microsoft Corporation',self.setup)
    def test_uac(self): self.assertIn('-Verb RunAs',self.setup)
    def test_cpp_workload(self): self.assertIn('Microsoft.VisualStudio.Workload.VCTools',self.setup)
    def test_wait_and_restart(self): self.assertIn("'--wait'",self.setup); self.assertIn('3010',self.setup)
    def test_build_continuation(self): self.assertIn('install_msvc_if_missing.ps1',self.build); self.assertIn('build_diagnostics_v09493.txt',self.build)
    def test_no_security_bypass(self):
        for forbidden in ('Add-MpPreference','Set-MpPreference','DisableRealtimeMonitoring','exclusionPath'):
            self.assertNotIn(forbidden,self.setup)
    def test_no_auto_launch(self): self.assertNotIn('LAUNCH_GAME.bat',self.build)
if __name__=='__main__': unittest.main()
