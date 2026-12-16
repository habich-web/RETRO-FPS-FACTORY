#!/usr/bin/env python3
"""Capture matching ownership images in the actual CAPTURE_AND_SEND workflow."""
import hashlib,json,os,subprocess,sys
from pathlib import Path
from capture_cathedral_views import valid_bmp
from audit_cathedral_green_ownership import run
CAMERAS=(('cathedral_room27_junction',27,35,30),
         ('cathedral_room39_junction',39,325,30),
         ('cathedral_room27_junction_close',27,65,22),
         ('cathedral_room39_junction_close',39,295,22))
def capture(root):
    folder=root/'reports'/'cathedral_visual'
    exe=root/'dist'/'RetroFPS'/'retro_fps_sector_demo.exe'
    probes=[]
    for stem,room,yaw,pitch in CAMERAS:
        normal=folder/(stem+'.bmp');owner=folder/(stem+'_surface_owner.bmp')
        owner.unlink(missing_ok=True)
        entry={'source_image':normal.name,'image':owner.name,'ok':False}
        if not valid_bmp(normal):
            entry['detail']='Missing or invalid normal BMP';probes.append(entry);continue
        cmd=[str(exe),'--seed','18484','--capture',str(owner.resolve()),
             '--capture-cathedral-room',str(room),'--capture-yaw-deg',str(yaw),
             '--capture-pitch-deg',str(pitch)]
        try:
            p=subprocess.run(cmd,cwd=exe.parent,capture_output=True,text=True,
                timeout=40,env=dict(os.environ,RETRO_FPS_SURFACE_OWNER_PROBE='1'))
            entry.update(returncode=p.returncode,detail=(p.stderr or '')[-1200:])
            entry['ok']=(p.returncode==0 and valid_bmp(owner) and
                          'SURFACE_OWNER_PROBE: stencil_bits=' in (p.stderr or ''))
            if entry['ok']:
                entry['sha256']=hashlib.sha256(owner.read_bytes()).hexdigest()
        except (OSError,subprocess.TimeoutExpired) as exc:entry['detail']=str(exc)
        probes.append(entry)
    manifest={'surface_owner_probes':probes,
              'surface_owner_status':'CAPTURED' if all(p['ok'] for p in probes) else 'INCOMPLETE'}
    (folder/'cathedral_multiview_manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
    if not all(p['ok'] for p in probes):
        print('ERROR: quick surface-owner captures incomplete',file=sys.stderr)
        for p in probes:
            if not p['ok']:print(p['image'],p.get('detail',''),file=sys.stderr)
        return 2
    return run(folder)
if __name__=='__main__':raise SystemExit(capture(Path(__file__).resolve().parents[1]))
