from pathlib import Path
import importlib.util
root=Path(__file__).resolve().parents[1]
menu=(root/'START_HERE.bat').read_text()
assert '9. One-click build + tests + cathedral evidence' in menu
assert 'if errorlevel 9 goto ONECLICK' in menu
assert 'if errorlevel 10 exit /b 0' in menu
script=(root/'tools/commands/ONE_CLICK_RELEASE_TEST.bat').read_text()
assert 'build_msvc_cmd.bat' in script and 'FAST_DEV.bat' in script and 'PACKAGE_DIAGNOSTICS.bat' in script
assert 'UPLOAD_TO_CHATGPT.zip' in script
assert 'one_click_executable_identity.txt' in script
assert 'if not "%BUILD_RC%"=="0" exit /b %BUILD_RC%' in script
spec=importlib.util.spec_from_file_location('package',root/'tools/package_cathedral_reports.py')
mod=importlib.util.module_from_spec(spec);spec.loader.exec_module(mod)
assert mod.current_quality_gate(root/'reports') == 'quality_gate_v' + (root/'VERSION').read_text().strip().replace('.', '_') + '.json'
print('PASS one-click routing, blocker propagation, current gate report inclusion')
