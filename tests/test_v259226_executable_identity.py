from pathlib import Path
root=Path(__file__).resolve().parents[1]
version=(root/'VERSION').read_text().strip()
source=(root/'engine/src/sector_demo.cpp').read_text()
header=(root/'engine/src/release_identity.h.in').read_text()
cmake=(root/'CMakeLists.txt').read_text()
script=(root/'tools/commands/ONE_CLICK_RELEASE_TEST.bat').read_text()
assert 'sectorBuildIdentity=RETRO_FPS_IDENTITY' in source
assert source.count('RETRO_FPS_WINDOW_TITLE')>=2
assert '#define RETRO_FPS_IDENTITY "RETRO FPS FACTORY " RETRO_FPS_RELEASE' in header
assert 'configure_file(' in cmake and 'release_identity.h.in' in cmake
assert 'CMAKE_CONFIGURE_DEPENDS' in cmake
assert 'findstr /X /C:"RETRO FPS FACTORY %EXPECTED_VERSION%"' in script
assert 'Refusing stale screenshot capture' in script
assert version and all(c.isdigit() or c=='.' for c in version)
print('Centralized native executable identity and stale-capture guard PASS')
