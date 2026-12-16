from pathlib import Path
import tempfile
import zipfile
import sys

root = Path(__file__).resolve().parents[1]
menu = (root / "START_HERE.bat").read_text()
script = (root / "tools/commands/AUTO_ARCHITECTURE_AB.bat").read_text()
assert "Automatic Gothic architecture A/B comparison" in menu
assert "if errorlevel 11 goto ARCHAB" in menu
assert 'set "RETRO_FPS_HIDE_ASSEMBLIES=1"' in script
assert 'set "RETRO_FPS_HIDE_ASSEMBLIES="' in script
assert "architecture_ab_normal.zip" in script and "architecture_ab_hidden.zip" in script
sys.path.insert(0, str(root / "tools"))
from package_architecture_ab import package
with tempfile.TemporaryDirectory() as tmp:
    reports = Path(tmp)
    for name in ("architecture_ab_normal.zip", "architecture_ab_hidden.zip"):
        with zipfile.ZipFile(reports / name, "w") as z:
            z.writestr("capture.bmp", b"test")
    result = package(reports)
    with zipfile.ZipFile(result) as z:
        assert z.testzip() is None
        assert len(z.namelist()) == 4
        assert "ARCHITECTURE_AB_VISIBILITY.json" in z.namelist()
print("PASS automatic architecture A/B packaging")
