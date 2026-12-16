#!/usr/bin/env python3
"""Continuous, resumable autonomous sessions. Ctrl+C or STOP_AGENT.bat stops after current cycle."""
import json
import os
from pathlib import Path
import subprocess
import sys
import time

ROOT=Path(__file__).resolve().parent.parent
STATE=ROOT/'reports'/'autonomous_development'
STOP=STATE/'STOP'
ROADMAP=ROOT/'config'/'autonomous_roadmap.txt'
WAVES=STATE/'continuous_waves.json'
# Repeatable improvement areas, each wave gets fresh scoped instructions; Codex must
# implement real source improvements and pass existing build and test gates.
AREAS=[
 'Investigate and fix one remaining legacy regression failure with a targeted test and source repair.',
 'Optimize cathedral geometry submission and primitive count without sacrificing visible architecture.',
 'Improve Gothic column, arch, vault and roof ownership connections and add regression coverage.',
 'Repair doorway material ownership, clipping, and green/white surface mismatches.',
 'Improve procedural masonry, window tracery and lighting variation without extra draw calls.',
 'Improve generator diversity across seeds and verify determinism and regeneration correctness.',
 'Improve gameplay reliability, pickups, enemies, or weapons while retaining control and HUD contracts.',
 'Profile a repeatable performance bottleneck and implement a measurable optimization.',
]

def log(msg):
    print(msg,flush=True)
    STATE.mkdir(parents=True,exist_ok=True)
    with (STATE/'continuous_agent.log').open('a',encoding='utf-8') as f:
        f.write(time.strftime('%Y-%m-%d %H:%M:%S')+' '+msg+'\n')

def replenish():
    # A completed roadmap is expanded with new, explicitly bounded tasks, never
    # with vague instructions to make arbitrary changes outside the project.
    data=json.loads(WAVES.read_text(encoding='utf-8')) if WAVES.exists() else {'wave':0}
    wave=int(data['wave'])+1
    with ROADMAP.open('a',encoding='utf-8') as f:
        f.write(f'\n# Continuous development wave {wave}\n')
        for i,area in enumerate(AREAS,1):
            f.write(f'Wave {wave}, task {i}: {area}\n')
    WAVES.write_text(json.dumps({'wave':wave},indent=2)+'\n',encoding='utf-8')
    log(f'Added reviewed development wave {wave}: {len(AREAS)} tasks')

def remaining_tasks():
    # Progress is reconciled by the underlying runner against verified Git history.
    from autonomous_developer import load_tasks, completed_tasks
    tasks=load_tasks()
    return len(tasks)-len(completed_tasks(tasks))


# Usage limits are external to the game engine. Never retry them in a tight loop.
import re
from datetime import datetime, timedelta

LIMIT_RE = re.compile(r'(usage limit|rate limit|too many requests|quota exceeded|purchase more credits|try again at)', re.I)
RETRY_RE = re.compile(r'try again at\s+(\d{1,2}):(\d{2})\s*(AM|PM)', re.I)

def latest_usage_limit():
    """Return (limited, reset_time) from the latest failed Codex invocation only."""
    events = STATE / 'events.jsonl'
    if not events.exists():
        return False, None
    try:
        rows = events.read_text(encoding='utf-8', errors='replace').splitlines()
        # Only consider the most recent agent_failed event, and only if it is the
        # final agent outcome. Older quota errors must not affect new failures.
        last = None
        for row in reversed(rows):
            obj = json.loads(row)
            if obj.get('event') == 'agent_failed':
                last = obj
                break
            if obj.get('event') == 'cycle_verified':
                return False, None
        if not last:
            return False, None
        tail = str(last.get('tail', ''))
        # The events tail may truncate the reset time. Check the matching cycle
        # transcript, which is written by the underlying runner.
        cycle = last.get('cycle')
        if isinstance(cycle, int):
            transcript = STATE / f'cycle_{cycle:02d}_agent.log'
            if transcript.exists():
                tail += '\n' + transcript.read_text(encoding='utf-8', errors='replace')[-12000:]
        if not LIMIT_RE.search(tail):
            return False, None
        match = RETRY_RE.search(tail)
        if not match:
            return True, None
        hour, minute, meridian = int(match[1]), int(match[2]), match[3].upper()
        if hour < 1 or hour > 12 or minute > 59:
            return True, None
        hour = (hour % 12) + (12 if meridian == 'PM' else 0)
        now = datetime.now().astimezone()
        reset = now.replace(hour=hour, minute=minute, second=0, microsecond=0)
        if reset <= now:
            # A reset time just passed may be stale; allow a small margin.
            if (now - reset).total_seconds() < 180:
                reset = now + timedelta(minutes=3)
            else:
                reset += timedelta(days=1)
        # Never trust a reset timestamp more than 12h away; use fallback.
        if reset - now > timedelta(hours=12):
            return True, None
        return True, reset
    except (OSError, ValueError, TypeError, KeyError, json.JSONDecodeError):
        return False, None

def wait_for_quota(reset):
    now = datetime.now().astimezone()
    # If the provider gave no usable reset, wait 30 minutes and recheck once.
    target = (reset + timedelta(seconds=45)) if reset else now + timedelta(minutes=30)
    log(f'Codex usage limit reached; PAUSED until {target.isoformat(timespec="seconds")}. '
        'Use STOP_AGENT.bat to stop safely at any time.')
    while not STOP.exists():
        seconds = (target - datetime.now().astimezone()).total_seconds()
        if seconds <= 0:
            log('Usage-limit pause finished; resuming from saved checkpoints.')
            return True
        time.sleep(min(5, max(0.2, seconds)))
    log('Stop requested during usage-limit pause; no new Codex session started.')
    return False

def main():
    STATE.mkdir(parents=True,exist_ok=True)
    STOP.unlink(missing_ok=True)  # Only on explicit new start; never during resume loop.
    log('Continuous agent started; STOP_AGENT.bat requests a graceful stop.')
    consecutive_failures=0
    try:
        while not STOP.exists():
            if remaining_tasks()==0:
                replenish()
            cmd=[sys.executable,'-u',str(ROOT/'tools'/'autonomous_developer.py'),
                 '--minutes','120','--max-cycles','12','--allow-unrestricted-codex']
            log('Starting resumable development batch (up to 120 minutes)')
            proc=subprocess.Popen(cmd,cwd=ROOT)
            try:
                rc=proc.wait()
            except KeyboardInterrupt:
                log('Keyboard interrupt: requesting stop; waiting for active cycle to finish.')
                STOP.write_text('Stop requested by user\n',encoding='utf-8')
                rc=proc.wait()
            if STOP.exists(): break
            # Archive per-batch summary before the next batch overwrites it.
            archive=STATE/'batch_history'
            archive.mkdir(exist_ok=True)
            index=len(list(archive.glob('batch_*.txt')))+1
            summary=STATE/'SUMMARY.txt'
            if summary.exists():
                (archive/f'batch_{index:05d}.txt').write_text(summary.read_text(encoding='utf-8'),encoding='utf-8')
            if rc:
                limited, reset = latest_usage_limit()
                if limited:
                    consecutive_failures = 0
                    if not wait_for_quota(reset):
                        break
                    continue
                consecutive_failures+=1
                log(f'Batch failed (exit {rc}); consecutive failures={consecutive_failures}')
                if consecutive_failures>=2:
                    log('Stopped after repeated errors to avoid uncontrolled retries.')
                    subprocess.run([sys.executable, str(ROOT/'tools'/'agent_health_report.py')], cwd=ROOT, check=False)
                    return rc
                time.sleep(3)
            else:
                consecutive_failures=0
                log('Batch completed; continuing with remaining tasks.')
    except KeyboardInterrupt:
        STOP.write_text('Stop requested by user\n',encoding='utf-8')
    log('Continuous agent stopped. Verified Git checkpoints and progress remain available for resume.')
    subprocess.run([sys.executable, str(ROOT/'tools'/'agent_health_report.py')], cwd=ROOT, check=False)
    return 0
if __name__=='__main__':
    sys.exit(main())
