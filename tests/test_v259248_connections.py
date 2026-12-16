import pathlib, subprocess, tempfile, shutil
root=pathlib.Path(__file__).resolve().parents[1]
source=(root/'engine/src/sector_demo.cpp').read_text()
assert '#include "architectural_connections.hpp"' in source
assert 'architecture::invalidOverlap(candidate,existing,neighborMargin)' in source
assert 'previous.attachment' in source
assert (root/'VERSION').read_text().strip()=='2.59.248'
compiler=shutil.which('g++') or shutil.which('clang++')
if compiler:
    with tempfile.TemporaryDirectory() as tmp:
        path=pathlib.Path(tmp)/'check.cpp'
        path.write_text('''#include "architectural_connections.hpp"\nint main(){using namespace architecture; Envelope a{0,0,1,0,1,7},b{1.95,0,1,.95,2,7};if(invalidOverlap(a,b))return 1;b.attachment=0;if(!invalidOverlap(a,b))return 2;b.attachment=7;b.x=0;if(!invalidOverlap(a,b))return 3;b.x=1.95;b.bottom=1.1;if(invalidOverlap(a,b))return 4;return 0;}''')
        exe=pathlib.Path(tmp)/'check'
        subprocess.run([compiler,'-std=c++20','-I',str(root/'engine/include'),str(path),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
print('v2.59.248 connection policy checks passed')
