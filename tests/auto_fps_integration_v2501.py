from pathlib import Path
root=Path(__file__).resolve().parents[1]
s=(root/'CAPTURE_AND_SEND.bat').read_text()
assert s.index('build_msvc_cmd.bat')<s.index('QUICK_CATHEDRAL_SCREENSHOT.bat')<s.index('AUTO_BENCHMARK_FPS.bat')<s.index('package_cathedral_evidence.py')
a=(root/'tools/commands/AUTO_BENCHMARK_FPS.bat').read_text()
assert '--seed 18484 --benchmark-seconds 30' in a
assert a.index('del /q "reports\\retro_fps_sector_fps.csv"')<a.index('--benchmark-seconds 30')
cpp=(root/'engine/src/sector_demo.cpp').read_text()
assert '--benchmark-seconds' in cpp and 'autoBenchmarkSeconds>0' in cpp
pack=(root/'tools/package_cathedral_evidence.py').read_text()
assert "if not fps_status['included']:" in pack
print('PASS unattended benchmark integrated with cathedral capture and evidence package')
