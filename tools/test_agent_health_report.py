"""Standalone smoke tests for automatic agent health summaries."""
import tempfile
from pathlib import Path
import agent_health_report as h

def main():
    with tempfile.TemporaryDirectory() as tmp:
        old = h.STATE
        try:
            h.STATE = Path(tmp)
            assert 'NOT CONFIRMED FINISHED' in h.build_report()
            (h.STATE / 'events.jsonl').write_text('\n'.join([
                '{"event":"session_started"}',
                '{"event":"baseline_measured","failures":["legacy_a"]}',
                '{"event":"cycle_verified","baseline_failures_remaining":["legacy_a"]}',
                '{"event":"session_finished","tasks_remaining":2}',
                'not-json',
            ]), encoding='utf-8')
            report = h.build_report()
            assert 'Verified cycles in last session: 1' in report
            assert 'Roadmap tasks remaining: 2' in report
            assert 'legacy_a' in report
            assert 'NOT VERIFIED by this report' in report
        finally:
            h.STATE = old
    print('PASS agent health report smoke tests')
if __name__ == '__main__':
    main()
