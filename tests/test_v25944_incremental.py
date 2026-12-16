from pathlib import Path
import importlib.util,tempfile
r=Path(__file__).resolve().parents[1];sp=importlib.util.spec_from_file_location('fd',r/'tools/fast_dev.py');m=importlib.util.module_from_spec(sp);sp.loader.exec_module(m)
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'engine').mkdir();(p/'engine/a.cpp').write_text('one');(p/'reports').mkdir()
 group,first,changed=m.changed_groups(p);assert group=='renderer' and changed
 (p/'reports/fast_dev_fingerprints.json').write_text(__import__('json').dumps(first))
 group,second,changed=m.changed_groups(p);assert not changed
 (p/'engine/a.cpp').write_text('two');group,third,changed=m.changed_groups(p)
 assert group=='renderer' and 'engine/a.cpp' in changed
assert '--group auto' in (r/'tools/commands/FAST_DEV.bat').read_text()
print('PASS incremental fingerprint detection and conservative renderer selection')
