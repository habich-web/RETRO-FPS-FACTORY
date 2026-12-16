#!/usr/bin/env python3
"""Reject incomplete Windows entrypoint packages before distribution."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parent.parent
required=["START_HERE.bat","CAPTURE_AND_SEND.bat","VERSION","tools/commands/QUICK_CATHEDRAL_SCREENSHOT.bat","tools/package_cathedral_evidence.py","tools/shared_sdl3.py","tools/incremental_test.py","tools/build_msvc_cmd.bat","tools/env_windows.bat","tools/artifact_hash.py","tools/architectural_integrity_gate.py","generator/build_game.py","generator/generate.py","generator/multifloor.py","generator/environment_art.py","generator/sprite_art.py","tools/commands/BUILD_AND_LAUNCH.bat","tools/commands/BUILD_ONLY.bat","tools/commands/GENERATE_NEW_GAME.bat","tools/commands/TEST_ALL.bat","tools/commands/TEST_CATHEDRAL.bat","engine/src/renderer.cpp","engine/src/main.cpp","CMakeLists.txt"]
missing=[f for f in required if not (root/f).is_file()]
for f in required: print(('MISSING' if f in missing else 'PASS')+' '+f)
if missing:sys.exit(1)
from root_folder_contract import main as verify_root
if verify_root():sys.exit(1)
for f in ["docs/README.md","docs/RELEASE_NOTES_v2_57_1.md"]:
 if not (root/f).is_file():
  print("MISSING "+f);sys.exit(1)
print('PASS required release entrypoints')

# Verify every quoted local batch invocation is backed by a real file.
import re
for batch in [root/'CAPTURE_AND_SEND.bat',root/'START_HERE.bat',*(root/'tools/commands').glob('*.bat')]:
    body=batch.read_text(encoding='utf-8',errors='replace')
    for match in re.finditer(r'(?im)^\s*call\s+"(tools\\[^"%]+\.bat)"',body):
        relative=match.group(1).replace('\\','/')
        if not (root/relative).is_file():
            print('MISSING batch dependency',batch.relative_to(root),relative)
            sys.exit(1)
print('PASS Windows batch dependency closure')
