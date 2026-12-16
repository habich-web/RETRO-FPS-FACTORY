"""Portable regression tests for short-session task planning and attempt persistence."""
import importlib.util
import tempfile
from pathlib import Path
from unittest.mock import patch

spec = importlib.util.spec_from_file_location('autonomous_developer', Path(__file__).with_name('autonomous_developer.py'))
module = importlib.util.module_from_spec(spec)
import sys
sys.path.insert(0, str(Path(__file__).parent))
spec.loader.exec_module(module)

assert 'ONE small' in module.scoped_prompt('Repair roof', 0, True)
assert 'previous short attempts' in module.scoped_prompt('Repair roof', 2, True)
assert module.scoped_prompt('Repair roof', 2, False) == 'Repair roof'
with tempfile.TemporaryDirectory() as d:
    with patch.object(module, 'STATE', Path(d)):
        assert module.task_attempts() == {}
        module.save_attempts({'abc': 3})
        assert module.task_attempts() == {'abc': 3}
print('PASS incremental_short_session_planning')
