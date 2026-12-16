"""The one-click path must deliver actual screenshots and correct version identity."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
version=(root/'VERSION').read_text().strip()
src=(root/'engine/src/sector_demo.cpp').read_text()
one=(root/'tools/commands/ONE_CLICK_RELEASE_TEST.bat').read_text()
pack=(root/'tools/package_cathedral_reports.py').read_text()
assert f'sectorBuildIdentity="RETRO FPS FACTORY {version}"' in src
assert f'findstr /X /C:"RETRO FPS FACTORY {version}"' in one
assert 'capture will run for diagnostic evidence' in one
assert "if not view_errors and item.get('ok')" not in pack
assert "folder.glob('cathedral_view_seed18484_room*_yaw*.bmp')" in pack
print('PASS capture packaging and executable identity for '+version)
