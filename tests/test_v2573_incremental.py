import pathlib, tempfile, subprocess, sys, os, json
root=pathlib.Path(__file__).resolve().parents[1]
script=root/'tools/incremental_test.py'
assert script.is_file()
with tempfile.TemporaryDirectory() as d:
 p=pathlib.Path(d)/'sample.py'
 p.write_text('print("OK")\n')
 # No CMake configuration: must execute rather than claim cached pass.
 r=subprocess.run([sys.executable,str(script),sys.executable,'-c','print(1)'],capture_output=True,text=True)
 assert r.returncode==0, r.stderr
 assert 'EXECUTING:' in r.stdout
print('PASS conservative native test cache contract')
