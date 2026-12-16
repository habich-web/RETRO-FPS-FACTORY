from pathlib import Path
root=Path(__file__).resolve().parents[1]
s=(root/'engine/src/sector_demo.cpp').read_text()
assert 'paired three-dimensional pilasters' in s
assert 'config/sector_settings.cfg' in s
assert (root/'config/sector_settings.cfg').is_file()
assert not list(root.glob('HISTORY_NOTE_*.txt'))
assert not (root/'README_PACKAGE_SPLIT.md').exists()
assert 'v0.97.0 - START HERE' in (root/'START_HERE.bat').read_text()
print('v0.97 source and root layout checks passed')
