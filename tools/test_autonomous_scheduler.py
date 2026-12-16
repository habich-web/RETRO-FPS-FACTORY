"""Offline scheduler smoke checks; no Codex or Windows build required."""
import importlib.util
from pathlib import Path
import sys
root = Path(__file__).resolve().parent
sys.path.insert(0, str(root))
spec = importlib.util.spec_from_file_location('runner', root / 'autonomous_developer.py')
mod = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mod)
a = 'Repair roof transitions'
assert mod.task_id(a) == mod.task_id(a)
assert mod.task_id(a) != mod.task_id(a + '!')
assert mod.failing_checks('FAIL test_one.py\nPASS test_two.py') == {'test_one.py'}
print('PASS scheduler task identifiers and failure parsing')
assert mod.assess_agent_result(124, ['engine/src/fix.cpp'], 140, True) == 'verify_timeout'
assert mod.assess_agent_result(0, ['tests/new.py'], 140, True) == 'verify_normal'
assert mod.assess_agent_result(124, [], 140, True) == 'reject_no_changes'
assert mod.assess_agent_result(124, ['engine/src/fix.cpp'], 30, True) == 'preserve_insufficient_time'
assert mod.assess_agent_result(1, ['engine/src/fix.cpp'], 140, True) == 'reject_agent_error'
assert mod.assess_agent_result(124, [f'x{i}' for i in range(31)], 140, True) == 'reject_scope'
print('PASS timeout salvage decision gates')
