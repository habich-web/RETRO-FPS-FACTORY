import pathlib
import re
import unittest
import shutil
import subprocess
import tempfile

class VaultIndices(unittest.TestCase):
    def test_index_sequence(self):
        source = (pathlib.Path(__file__).resolve().parents[1] / "engine/src/renderer.cpp").read_text()
        self.assertIn('std::strcmp(indexedVault,"1")==0', source)
        start = source.index(" static const auto indices=[](){", source.index("// Submit indexed triangles"))
        end = source.index(" }();", start)+len(" }();")
        code = source[start:end]
        compiler = shutil.which("cl") or shutil.which("g++")
        if not compiler:
            self.skipTest("C++ compiler unavailable")
        probe = '#include <array>\n#include <cstddef>\n#include <cassert>\nusing std::size_t;using GLushort=unsigned short;constexpr int kVaultTiles=36;\nint main(){\n'+code+'''
        size_t n=0;
        for(int y=0;y<36;++y)for(int x=0;x<36;++x){
            int expected[]={y*37+x,y*37+x+1,(y+1)*37+x+1,y*37+x,(y+1)*37+x+1,(y+1)*37+x};
            for(int v:expected){assert(indices[n]==v);++n;}
        }
        assert(n==indices.size());
        }
        '''
        with tempfile.TemporaryDirectory() as d:
            cpp=pathlib.Path(d)/"probe.cpp"
            exe=pathlib.Path(d)/"probe.exe"
            cpp.write_text(probe)
            args=[compiler,"/nologo","/std:c++20",str(cpp),"/Fe:"+str(exe)] if pathlib.Path(compiler).stem.lower()=="cl" else [compiler,"-std=c++20",str(cpp),"-o",str(exe)]
            subprocess.run(args,cwd=d,check=True)
            subprocess.run([str(exe)],cwd=d,check=True)

if __name__=="__main__":
    unittest.main()
