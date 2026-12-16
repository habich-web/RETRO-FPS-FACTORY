"""Interactive local Codex sign-in; never capture tokens or login output."""
import argparse
import subprocess
import sys
from autonomous_developer import tool_command, codex_authenticated

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--check-only', action='store_true')
    args = parser.parse_args()
    if codex_authenticated():
        print('SUCCESS: Codex authentication is available.')
        return 0
    if args.check_only:
        print('Codex authentication required. Starting a session will offer interactive sign-in.')
        return 3
    print('Starting interactive Codex sign-in. Follow the instructions shown by Codex.')
    print('Do not send login codes, passwords or API keys in chat or logs.')
    try:
        result = subprocess.run(tool_command('codex', 'login'), check=False)
    except OSError as exc:
        print(f'Unable to start Codex login: {exc}')
        return 2
    if result.returncode == 0 and codex_authenticated():
        print('SUCCESS: Codex login verified.')
        return 0
    print('Codex login was not verified. Retry by starting a session or selecting option 7.')
    return 3

if __name__ == '__main__':
    sys.exit(main())
