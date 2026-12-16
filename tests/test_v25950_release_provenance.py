from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
version=(root/'VERSION').read_text().strip()
source=(root/'engine/src/sector_demo.cpp').read_text()
package=(root/'tools/package_cathedral_reports.py').read_text()
assert 'sectorBuildIdentity=RETRO_FPS_IDENTITY' in source
assert 'RETRO_FPS_RELEASE' in (root/'CMakeLists.txt').read_text()
assert '#define RETRO_FPS_IDENTITY "RETRO FPS FACTORY " RETRO_FPS_RELEASE' in (root/'engine/src/release_identity.h.in').read_text()
assert "'release': (Path(__file__).resolve().parents[1] / 'VERSION')" in package
assert '--version' in source
assert 'cathedral_executable_identity.txt' in package
assert 'executable identity missing or mismatched' in package
assert 'executable_sha256' in package
assert 'built cathedral executable missing for provenance' in package
print('PASS release provenance '+version)
assert 'captured executable hash does not match packaged executable' in package
assert 'executable_sha256' in (root/'tools/capture_cathedral_views.py').read_text()
