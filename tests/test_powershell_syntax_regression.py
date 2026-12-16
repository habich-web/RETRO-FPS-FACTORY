import pathlib, re, unittest
ROOT=pathlib.Path(__file__).resolve().parents[1]
class PowerShellRegression(unittest.TestCase):
    def test_no_bash_redirection_in_bootstraps(self):
        for name in ('bootstrap_compiler.ps1','bootstrap_cmake.ps1'):
            text=(ROOT/'tools'/name).read_text()
            self.assertNotRegex(text,r'(?<!\S)1>&2(?!\S)',name)
    def test_compiler_messages_do_not_pollute_stdout(self):
        text=(ROOT/'tools/bootstrap_compiler.ps1').read_text()
        self.assertIn("[Console]::Error.WriteLine('INFO: Downloading",text)
        self.assertIn('Write-Output $compilerDir',text)
    def test_batch_captures_bootstrap_errors(self):
        text=(ROOT/'tools/env_windows.bat').read_text()
        self.assertIn('bootstrap_compiler.ps1',text)
        self.assertIn('if errorlevel 1 (',text)
        self.assertIn('type "%RFF_COMPILER_FILE%"',text)
if __name__=='__main__': unittest.main()
