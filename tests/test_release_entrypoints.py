from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
required=["START_HERE.bat","tools/build_msvc_cmd.bat","tools/architectural_integrity_gate.py","tools/commands/BUILD_ONLY.bat","tools/commands/BUILD_AND_LAUNCH.bat","tools/commands/GENERATE_NEW_GAME.bat","tools/commands/TEST_CATHEDRAL.bat","tools/commands/TEST_ALL.bat","LAUNCH_GAME.bat"]
for path in required:
 assert (root/path).is_file(),f"Required release entrypoint missing: {path}"
for cmd in ["BUILD_ONLY.bat","BUILD_AND_LAUNCH.bat"]:
 data=(root/"tools/commands"/cmd).read_text()
 assert 'tools\\build_msvc_cmd.bat' in data,cmd
print("PASS: mandatory build entrypoints present")
