from pathlib import Path
import importlib.util, tempfile, json
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('fast_dev',ROOT/'tools/fast_dev.py')
m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
assert len(m.select('renderer'))==len(set(m.select('renderer')))
assert len(m.select('all'))>=len(m.select('renderer'))
assert 'FAST_DEV.bat' in (ROOT/'START_HERE.bat').read_text()
assert 'if errorlevel 10 exit /b 0' in (ROOT/'START_HERE.bat').read_text()
with tempfile.TemporaryDirectory() as d:
    r=Path(d);(r/'tests').mkdir();(r/'VERSION').write_text('test')
    assert m.run('packaging',r)==1
    j=json.loads((r/'reports/fast_dev_latest.json').read_text())
    assert j['failed']==len(m.select('packaging')) and j['release_approved'] is False
print('PASS: fast pipeline selection, fail-closed behavior, release approval separation')
