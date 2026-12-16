#!/usr/bin/env bash
# Runs only inside the isolated Ubuntu guest. Never modifies host files.
set -Eeuo pipefail
umask 077
INPUT=${1:?source archive required}
SESSION=${2:?session identifier required}
MODE=${3:-sandboxed}
[[ "$MODE" == sandboxed || "$MODE" == guest-unsandboxed ]] || { echo "Invalid mode" >&2; exit 5; }
ROOT="$HOME/retrofps_sessions/$SESSION"
mkdir -p "$ROOT"
[[ ! -e "$ROOT/work" ]] || { echo 'Session already exists; refusing overwrite'; exit 3; }
mkdir -p "$ROOT/work" "$ROOT/reports"
# The host archive is created from a strictly filtered local source tree.
tar -xzf "$INPUT" -C "$ROOT/work" --no-same-owner --no-same-permissions
cd "$ROOT/work/RETRO_FPS_FACTORY"
git init -q
git config user.name 'RetroFPS Guest Agents'
git config user.email 'agents@localhost'
git add -A && git commit -qm 'Imported source baseline'
# Fail early rather than silently producing four failed agent runs.
if ! codex exec --help 2>&1 | grep -q -- '--sandbox'; then
  echo 'ERROR: Codex CLI does not support expected --sandbox flag.' >&2
  exit 4
fi
# User namespaces can be prohibited by Ubuntu/VirtualBox, causing Codex bwrap to fail.
# Never silently fall back to unsandboxed execution.
if [[ "$MODE" == sandboxed ]] && ! unshare -Urn true >/dev/null 2>&1; then
  printf '%s\n' 'BLOCKED: Ubuntu guest does not permit the user/network namespaces required by Codex bubblewrap.' \
    'No agents were started. Re-run with separately approved guest-unsandboxed mode only if VM isolation is acceptable.' > "$ROOT/reports/SESSION_STATUS.txt"
  cd "$ROOT"
  tar -czf "$HOME/retrofps_sessions/${SESSION}_result.tar.gz" reports
  printf 'RESULT_READY %s\n' "$HOME/retrofps_sessions/${SESSION}_result.tar.gz"
  exit 20
fi
BASE=$(git rev-parse HEAD)
printf '%s\n' "$BASE" > "$ROOT/reports/baseline.txt"
# Capture baseline results BEFORE agents change source; compare the same suite later.
base_test_exit=0
if [[ -d tests ]]; then
  timeout 900s python3 -m unittest discover -s tests -p 'test_*.py' > "$ROOT/reports/baseline_unittest.log" 2>&1 || base_test_exit=$?
fi
printf '%s\n' "$base_test_exit" > "$ROOT/reports/baseline_unittest.exit"
# Sequential isolation avoids concurrent writes and reduces cross-agent conflicts.
# All four Codex invocations are bounded and logged; no destructive cleanup.
run_agent() {
  local role="$1" task="$2"
  local output="$ROOT/reports/${role}.log" result=0
  echo "BEGIN $role"
  # CLI 0.166 rejects --full-auto after `exec`. Use explicit supported sandbox.
  local sandbox_mode=workspace-write
  [[ "$role" == reviewer ]] && sandbox_mode=read-only
  local -a codex_args=(exec --sandbox "$sandbox_mode" --skip-git-repo-check)
  if [[ "$MODE" == guest-unsandboxed ]]; then
    codex_args=(exec --dangerously-bypass-approvals-and-sandbox --skip-git-repo-check)
  fi
  timeout --signal=TERM --kill-after=30s 1800s codex "${codex_args[@]}" "$task" > "$output" 2>&1 || result=$?
  if grep -Eq 'bwrap:|Failed RTM_NEWADDR|Operation not permitted|unexpected argument' "$output"; then
    echo "BLOCKED: sandbox or CLI invocation failure" >> "$output"
    [[ "$result" -ne 0 ]] || result=90
  fi
  printf '%s\n' "$result" > "$ROOT/reports/$role.exit"
  git add -A
  git commit -qm "$role changes" || true
  echo "END $role exit=$result"
  return 0
}
run_agent architecture 'You are architecture agent 1 working on RETRO FPS FACTORY. Implement substantive cathedral geometry fixes, especially door openings, vault supports and roof junctions. Work only within this repository. Preserve Windows launchers and security. Do not claim runtime validation without proof. Add regression tests for changes.'
run_agent rendering 'You are rendering agent 2 working on RETRO FPS FACTORY. Improve actual gothic architectural rendering, material consistency, and performance without regressing F8/F9 diagnostics. Implement code, not just a plan. Work only within this repository. Add meaningful tests.'
run_agent gameplay 'You are gameplay agent 3 working on RETRO FPS FACTORY. Improve procedural generation, combat, enemy or pickup presentation while retaining existing controls and HUD requirements. Implement changes with tests. Work only within this repository.'
# Independent reviewer sees resulting code and produces report; explicitly no edits.
run_agent reviewer 'You are an independent reviewer. Review all changes since the initial commit for regressions, security concerns, broken Windows scripts, build risks, architectural correctness and test gaps. Do not modify any files. Write your findings in your response with severity and file references.'
compile_exit=0
python3 -m compileall -q generator > "$ROOT/reports/python_compile.log" 2>&1 || compile_exit=$?
echo "$compile_exit" > "$ROOT/reports/python_compile.exit"
if [[ -d tests ]]; then
  test_exit=0
  timeout 900s python3 -m unittest discover -s tests -p 'test_*.py' > "$ROOT/reports/unittest.log" 2>&1 || test_exit=$?
  echo "$test_exit" > "$ROOT/reports/unittest.exit"
fi
printf '%s\n' "$(git rev-parse HEAD)" > "$ROOT/reports/final.txt"
if grep -Eq '^[1-9][0-9]*$' "$ROOT/reports/architecture.exit" "$ROOT/reports/rendering.exit" "$ROOT/reports/gameplay.exit" "$ROOT/reports/reviewer.exit"; then
  printf 'WARNING: One or more Codex roles failed. Inspect role logs.\n' > "$ROOT/reports/SESSION_STATUS.txt"
else
  printf 'All Codex roles exited zero. Review and runtime validation still required.\n' > "$ROOT/reports/SESSION_STATUS.txt"
fi
git diff --stat "$BASE" HEAD > "$ROOT/reports/changes.txt"
if [[ "$BASE" == "$(git rev-parse HEAD)" ]]; then
  printf 'NO_SOURCE_CHANGES: agent exit codes alone are not development success.\n' >> "$ROOT/reports/SESSION_STATUS.txt"
fi
printf 'EXECUTION_MODE=%s\n' "$MODE" >> "$ROOT/reports/SESSION_STATUS.txt"
# Fail closed: test success is required; baseline failure is never silently accepted.
verdict=PASS
for role in architecture rendering gameplay reviewer; do
  if [[ "$(cat "$ROOT/reports/$role.exit")" != 0 ]]; then verdict=BLOCKED; fi
done
if [[ "$(git rev-parse HEAD)" == "$BASE" ]]; then verdict=BLOCKED; fi
if [[ "$(cat "$ROOT/reports/unittest.exit" 2>/dev/null || echo 1)" != 0 ]]; then verdict=FAIL; fi
if [[ "$(cat "$ROOT/reports/python_compile.exit")" != 0 ]]; then verdict=FAIL; fi
printf 'BASELINE_TEST_EXIT=%s\nFINAL_TEST_EXIT=%s\nRELEASE_VERDICT=%s\n' \
  "$base_test_exit" "$(cat "$ROOT/reports/unittest.exit" 2>/dev/null || echo missing)" "$verdict" > "$ROOT/reports/RELEASE_DECISION.txt"
# Compare unittest failure/error counts when the suite reports a standard summary.
extract_bad_count() {
  local file="$1" summary
  summary=$(grep -E '^FAILED \(' "$file" | tail -1 || true)
  if [[ -z "$summary" ]]; then echo unknown; return; fi
  python3 - "$summary" <<'PYCOUNT'
import re,sys
s=sys.argv[1]
print(sum(int(n) for n in re.findall(r'(?:failures|errors)=(\d+)',s)))
PYCOUNT
}
base_bad=$(extract_bad_count "$ROOT/reports/baseline_unittest.log")
final_bad=$(extract_bad_count "$ROOT/reports/unittest.log")
printf 'BASELINE_FAILURES_ERRORS=%s\nFINAL_FAILURES_ERRORS=%s\n' "$base_bad" "$final_bad" >> "$ROOT/reports/RELEASE_DECISION.txt"
if [[ "$base_bad" != unknown && "$final_bad" != unknown && "$final_bad" -gt "$base_bad" ]]; then
  echo 'REGRESSION: increased failure/error count.' >> "$ROOT/reports/RELEASE_DECISION.txt"
fi
if [[ "$base_test_exit" != 0 ]]; then
  echo 'BASELINE_UNHEALTHY: full suite already failed before changes; compare detailed logs.' >> "$ROOT/reports/RELEASE_DECISION.txt"
fi
cd "$ROOT/work"
tar -czf "$ROOT/source_result.tar.gz" RETRO_FPS_FACTORY
cd "$ROOT"
tar -czf "$HOME/retrofps_sessions/${SESSION}_result.tar.gz" reports source_result.tar.gz
printf 'RESULT_READY %s\n' "$HOME/retrofps_sessions/${SESSION}_result.tar.gz"
