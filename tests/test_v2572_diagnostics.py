from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
s=(root/'engine/src/sector_demo.cpp').read_text()
assert 'RETRO FPS FACTORY 2.57.5' in s
assert '--geometry-report' in s and 'CLOSED_PORTAL' in s and 'LARGE_PORTAL_HEADER' in s
assert 'std::fclose(report)' in s
assert '--geometry-report' in (root/'tools/commands/TEST_CATHEDRAL.bat').read_text()
assert 'v2.57.5' in (root/'START_HERE.bat').read_text()
print('PASS v2.57.5 geometry diagnostics and build identity source contracts')
