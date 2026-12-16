#!/usr/bin/env bash
# Ubuntu guest only. Temporary, consent-gated namespace repair; restores settings on exit.
set -Eeuo pipefail
umask 077
ACTION=${1:-diagnose}
probe() { unshare -Urn true >/dev/null 2>&1; }
status() {
  echo "User/network namespace probe: $(if probe; then echo PASS; else echo BLOCKED; fi)"
  for key in kernel.unprivileged_userns_clone user.max_user_namespaces user.max_net_namespaces kernel.apparmor_restrict_unprivileged_userns; do
    sysctl "$key" 2>/dev/null || true
  done
}
collect_diagnostics() {
  local out="$1"
  mkdir -p "$(dirname "$out")"
  {
    echo 'RETRO FPS FACTORY guest namespace diagnostics (no credentials collected)'
    date -u '+UTC %Y-%m-%dT%H:%M:%SZ'
    uname -sr
    status
    for args in '-U' '-Ur' '-Urn'; do
      echo "PROBE: unshare $args true"
      unshare "$args" true 2>&1 || echo "EXIT: $?"
    done
    if command -v aa-status >/dev/null 2>&1; then
      echo 'APPARMOR STATUS:'
      aa-status --enabled 2>&1 || true
    fi
    if [[ -r /proc/self/attr/current ]]; then
      echo 'CURRENT APPARMOR PROFILE:'
      cat /proc/self/attr/current
    fi
    echo 'No host settings or persistent sysctls changed by diagnostic collection.'
  } > "$out" 2>&1
}

case "$ACTION" in
  diagnose) status; if probe; then exit 0; else exit 20; fi ;;
  run)
    shift
    [[ $# -gt 0 ]] || { echo 'Missing guest session command' >&2; exit 2; }
    if probe; then exec "$@"; fi
    diag_dir="$HOME/retrofps_sessions/namespace-diagnostics"
    mkdir -p "$diag_dir"
    diag_file="$diag_dir/namespace-$(date -u +%Y%m%d-%H%M%S)-$$.txt"
    collect_diagnostics "$diag_file"
    echo "DIAGNOSTICS_SAVED $diag_file"
    echo 'BLOCKED: guest user/network namespace probe failed.' >&2
    echo 'Repair requires explicit approval. It temporarily relaxes guest-wide namespace restrictions while this session runs.' >&2
    echo 'The change affects other processes in Ubuntu during the session; Windows host settings are not changed.' >&2
    read -r -p 'Type REPAIR to approve temporary guest namespace repair, or press Enter to cancel: ' answer
    [[ "$answer" == REPAIR ]] || { echo 'Repair declined; no changes made.' >&2; exit 20; }
    # Capture exact values, then modify ONLY restrictive settings. Prior versions
    # accidentally selected value 1 (enabled) instead of value 0 (disabled).
    declare -a keys=() originals=()
    for key in kernel.unprivileged_userns_clone kernel.apparmor_restrict_unprivileged_userns; do
      if current=$(sysctl -n "$key" 2>/dev/null); then
        [[ "$current" == 0 || "$current" == 1 ]] || { echo "Unsupported $key=$current; refusing repair" >&2; exit 21; }
        case "$key:$current" in
          kernel.unprivileged_userns_clone:0|kernel.apparmor_restrict_unprivileged_userns:1)
            keys+=("$key"); originals+=("$current");;
        esac
      fi
    done
    if [[ ${#keys[@]} -eq 0 ]]; then echo 'No supported restrictive sysctl detected; refusing repair.' >&2; exit 21; fi
    sudo -v
    declare -a changed_keys=() changed_originals=()
    restore() {
      local i failed=0
      for ((i=${#changed_keys[@]}-1;i>=0;i--)); do
        if ! sudo -n sysctl -q -w "${changed_keys[i]}=${changed_originals[i]}"; then
          echo "CRITICAL: Could not restore ${changed_keys[i]}=${changed_originals[i]}" >&2
          failed=1
        fi
      done
      return "$failed"
    }
    on_exit() {
      local prior=$?
      trap - EXIT
      if ! restore; then
        echo 'CRITICAL: Ubuntu security setting restoration failed; inspect guest before another run.' >&2
        exit 24
      fi
      echo "RESTORATION_VERIFIED: original namespace sysctl values restored."
      exit "$prior"
    }
    trap on_exit EXIT
    trap 'exit 130' INT
    trap 'exit 143' TERM
    for ((i=0;i<${#keys[@]};i++)); do
      key=${keys[i]}
      if [[ "$key" == kernel.unprivileged_userns_clone ]]; then target=1; else target=0; fi
      # Record BEFORE attempting the write, to restore even after a partial failure.
      changed_keys+=("$key"); changed_originals+=("${originals[i]}")
      if ! sudo sysctl -q -w "$key=$target"; then
        echo "BLOCKED: Unable to change $key" >&2
        exit 22
      fi
      actual=$(sysctl -n "$key" 2>/dev/null || echo unreadable)
      echo "VERIFY: $key=$actual (temporary target $target; original ${originals[i]})"
      if [[ "$actual" != "$target" ]]; then echo "BLOCKED: $key did not change" >&2; exit 22; fi
    done
    if ! probe; then
      collect_diagnostics "$diag_file"
      echo 'BLOCKED: namespace probe still fails after targeted repair.' >&2
      echo "DIAGNOSTICS_SAVED $diag_file"
      exit 23
    fi
    echo 'PASS: namespace probe after temporary repair; starting session.'
    "$@"
    ;;
  *) echo 'Usage: GUEST_SANDBOX_REPAIR.sh diagnose|run COMMAND...' >&2; exit 2 ;;
esac
