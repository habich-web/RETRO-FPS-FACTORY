"""Compile the production distribution collector without SDL or a GPU."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


class FrameDistributionTests(unittest.TestCase):
    def test_distribution(self):
        path = Path(__file__).resolve().parents[1] / "engine/src/sector_demo.cpp"
        source = path.read_text(encoding="utf-8")
        self.assertEqual(source.count("benchmarkTimes.add(frameMs);"), 1)
        self.assertIn("if(fpsBenchmark)benchmarkTimes.report(stderr);", source)
        start = source.index("class BenchmarkFrameTimes {")
        end = source.index("// End benchmark frame distribution", start)
        code = """
#include <vector>
#include <cmath>
#include <cstdio>
#include <algorithm>
""" + source[start:end] + """
int main(){
 BenchmarkFrameTimes empty;empty.report(stdout);
 BenchmarkFrameTimes pair;pair.add(30);pair.add(10);pair.report(stdout);
 BenchmarkFrameTimes full;full.start();
 for(int i=101;i>=1;--i)full.add(i);
 full.report(stdout);
 BenchmarkFrameTimes exact;
 for(int i=1;i<=100;++i)exact.add(i);
 exact.report(stdout);
 BenchmarkFrameTimes bad;bad.add(1);bad.add(0);bad.report(stdout);
 BenchmarkFrameTimes overflow;overflow.start();
 for(int i=0;i<131073;++i)overflow.add(10);
 overflow.report(stdout);
}
"""
        compiler = shutil.which("g++") or shutil.which("clang++") or shutil.which("cl")
        vcvars = Path(os.environ.get("ProgramFiles", r"C:\Program Files")) / (
            "Microsoft Visual Studio/2022/Enterprise/VC/Auxiliary/Build/vcvars64.bat")
        use_vcvars = not compiler and os.name == "nt" and vcvars.is_file()
        if not compiler and not use_vcvars:
            if os.environ.get("GITHUB_ACTIONS") == "true":
                self.fail("C++20 compiler required in GitHub regression suite")
            self.skipTest("C++20 compiler unavailable")
        with tempfile.TemporaryDirectory() as tmp:
            src = Path(tmp) / "distribution.cpp"
            exe = Path(tmp) / "distribution.exe"
            src.write_text(code, encoding="utf-8")
            if use_vcvars:
                build = Path(tmp) / "build-distribution.cmd"
                build.write_text(
                    f'@echo off\ncall "{vcvars}" || exit /b 1\n'
                    'cl /nologo /std:c++20 /EHsc distribution.cpp /Fe:distribution.exe\n',
                    encoding="utf-8"
                )
                subprocess.run([os.environ.get("COMSPEC", "cmd.exe"), "/d", "/c", build.name],
                               cwd=tmp, check=True)
            else:
                if Path(compiler).name.lower() in ("cl", "cl.exe"):
                    args = ["/std:c++20", "/EHsc", str(src), "/Fe:"+str(exe)]
                else:
                    args = ["-std=c++20", str(src), "-o", str(exe)]
                subprocess.run([compiler, *args], cwd=tmp, check=True)
            rows = subprocess.check_output([str(exe)], cwd=tmp, text=True).splitlines()
        self.assertEqual(len(rows), 6)
        for i in (0, 4, 5):
            self.assertIn("DISTRIBUTION: unavailable", rows[i])
        self.assertIn("median_ms=20.000000 p95_ms=30.000000 one_percent_low_fps=unavailable", rows[1])
        self.assertIn("median_ms=51.000000 p95_ms=96.000000 one_percent_low_fps=9.950249 slowest_frames=2", rows[2])
        self.assertIn("median_ms=50.500000 p95_ms=95.000000 one_percent_low_fps=10.000000 slowest_frames=1", rows[3])


if __name__ == "__main__":
    unittest.main()
