#!/usr/bin/env python3
"""Reproducible multi-view cathedral captures; requires the built Windows executable."""
import argparse,csv,json,subprocess,struct,hashlib,os
from pathlib import Path

def select_rooms(path):
    """Prioritize decorated cathedral rooms with door-height portal boundaries."""
    with open(path,encoding='utf-8-sig',newline='') as f:
        rows=list(csv.DictReader(f))
    by_room={}
    for row in rows:
        if row.get('kind') not in ('72','73'):continue
        room=int(row['room'])
        data=by_room.setdefault(room,{'portal':0,'walls':0,'door_candidate':0,'vault':0})
        data['walls']+=1
        portal=int(row.get('neighbor') or '-1')>=0
        if portal:data['portal']+=1
        if portal and float(row.get('lintel') or 0)>0:data['door_candidate']+=1
        if str(row.get('vault_eligible','0'))=='1':data['vault']=1
    return sorted(by_room,key=lambda r:(-by_room[r]['door_candidate'],-by_room[r]['vault'],-by_room[r]['portal'],-by_room[r]['walls'],r))[:2]

def valid_bmp(path):
    """Reject stale, truncated, non-BMP or empty captures."""
    if not path.is_file(): return False
    with path.open('rb') as f: header=f.read(54)
    if len(header)<54 or header[:2]!=b'BM': return False
    declared=struct.unpack_from('<I',header,2)[0]
    width,height=struct.unpack_from('<ii',header,18)
    return width>0 and height!=0 and declared>=54 and path.stat().st_size>=declared

def capture(exe,geometry,output,seed):
    output.mkdir(parents=True,exist_ok=True)
    selected=select_rooms(geometry)
    result={'seed':seed,'rooms':selected,'captures':[],'upward_captures':[],'status':'INCOMPLETE', 'executable_sha256':hashlib.sha256(exe.read_bytes()).hexdigest()}
    for room in selected:
        for yaw in (0,90,180,270):
            name=f'cathedral_view_seed{seed}_room{room}_yaw{yaw}.bmp'
            cmd=[str(exe),'--seed',str(seed),'--capture',str((output/name).resolve()),'--capture-cathedral-room',str(room),'--capture-yaw-deg',str(yaw)]
            target=output/name
            # Never allow an old capture to masquerade as the new executable's output.
            if target.exists(): target.unlink()
            try:
                p=subprocess.run(cmd,cwd=exe.parent,capture_output=True,text=True,timeout=35)
                ok=p.returncode==0 and valid_bmp(output/name)
                result['captures'].append({'image':name,'room':room,'yaw':yaw,'ok':ok,'returncode':p.returncode,'sha256':hashlib.sha256(target.read_bytes()).hexdigest() if ok else None,'detail':(p.stderr or '')[-400:]})
            except (OSError,subprocess.TimeoutExpired) as e:
                result['captures'].append({'image':name,'room':room,'yaw':yaw,'ok':False,'detail':str(e)})
    # v2.59.207: roof-facing captures, same center/seed, +38 degrees pitch.
    # Keep the original eight horizontal views untouched for historical comparison.
    for room in selected:
        for yaw in (0,180):
            name=f'cathedral_vault_seed{seed}_room{room}_yaw{yaw}_pitch38.bmp'
            target=output/name
            cmd=[str(exe),'--seed',str(seed),'--capture',str(target.resolve()),
                 '--capture-cathedral-room',str(room),'--capture-yaw-deg',str(yaw),
                 '--capture-pitch-deg','38']
            if target.exists():target.unlink()
            try:
                p=subprocess.run(cmd,cwd=exe.parent,capture_output=True,text=True,timeout=35)
                ok=p.returncode==0 and valid_bmp(target)
                result['upward_captures'].append({'image':name,'room':room,'yaw':yaw,
                    'pitch_degrees':38,'ok':ok,'returncode':p.returncode,
                    'sha256':hashlib.sha256(target.read_bytes()).hexdigest() if ok else None,
                    'detail':(p.stderr or '')[-400:]})
            except (OSError,subprocess.TimeoutExpired) as e:
                result['upward_captures'].append({'image':name,'room':room,'yaw':yaw,
                    'pitch_degrees':38,'ok':False,'detail':str(e)})
    # v2.59.301: run the same camera poses with a diagnostic clear color.
    # This distinguishes genuinely uncovered pixels from dark, textured
    # masonry without changing the normal/hidden A/B screenshot content.
    result['void_probes']=[]
    for item in result['upward_captures']:
        if not item['ok']:continue
        name=item['image'].replace('.bmp','_void_probe.bmp')
        target=output/name
        cmd=[str(exe),'--seed',str(seed),'--capture',str(target.resolve()),
             '--capture-cathedral-room',str(item['room']),
             '--capture-yaw-deg',str(item['yaw']),'--capture-pitch-deg','38']
        if target.exists():target.unlink()
        env=dict(os.environ,RETRO_FPS_VOID_PROBE='1')
        try:
            proc=subprocess.run(cmd,cwd=exe.parent,capture_output=True,text=True,timeout=35,env=env)
            ok=proc.returncode==0 and valid_bmp(target)
            result['void_probes'].append({'image':name,'source_image':item['image'],
                'ok':ok,'returncode':proc.returncode,
                'sha256':hashlib.sha256(target.read_bytes()).hexdigest() if ok else None})
        except (OSError,subprocess.TimeoutExpired) as exc:
            result['void_probes'].append({'image':name,'source_image':item['image'],
                'ok':False,'detail':str(exc)})
    result['void_probe_status']='CAPTURED' if len(result['void_probes'])==4 and all(p['ok'] for p in result['void_probes']) else 'INCOMPLETE'
    # v2.59.302: capture actual sector_demo depth-tested surface ownership.
    result['surface_owner_probes']=[]
    for item in result['upward_captures']:
        if not item['ok']:continue
        name=item['image'].replace('.bmp','_surface_owner.bmp')
        target=output/name
        cmd=[str(exe),'--seed',str(seed),'--capture',str(target.resolve()),
             '--capture-cathedral-room',str(item['room']),
             '--capture-yaw-deg',str(item['yaw']),'--capture-pitch-deg','38']
        if target.exists():target.unlink()
        try:
            proc=subprocess.run(cmd,cwd=exe.parent,capture_output=True,text=True,timeout=35,
                                env=dict(os.environ,RETRO_FPS_SURFACE_OWNER_PROBE='1'))
            evidence=(proc.stderr or '')[-700:]
            ok=proc.returncode==0 and valid_bmp(target) and 'SURFACE_OWNER_PROBE: stencil_bits=' in evidence
            result['surface_owner_probes'].append({'image':name,'source_image':item['image'],
                'ok':ok,'returncode':proc.returncode,'detail':evidence,
                'sha256':hashlib.sha256(target.read_bytes()).hexdigest() if ok else None})
        except (OSError,subprocess.TimeoutExpired) as exc:
            result['surface_owner_probes'].append({'image':name,'source_image':item['image'],'ok':False,'detail':str(exc)})
    result['surface_owner_status']='CAPTURED' if len(result['surface_owner_probes'])==4 and all(p['ok'] for p in result['surface_owner_probes']) else 'INCOMPLETE'
    # v2.59.306: same camera poses, depth buffer occupancy (orange=no depth,
    # teal=depth-writing geometry). Independent of stencil ownership.
    result['depth_occupancy_probes']=[]
    for item in result['upward_captures']:
        if not item['ok']:continue
        name=item['image'].replace('.bmp','_depth_occupancy.bmp')
        target=output/name
        cmd=[str(exe),'--seed',str(seed),'--capture',str(target.resolve()),
             '--capture-cathedral-room',str(item['room']),
             '--capture-yaw-deg',str(item['yaw']),'--capture-pitch-deg','38']
        if target.exists():target.unlink()
        try:
            proc=subprocess.run(cmd,cwd=exe.parent,capture_output=True,text=True,timeout=35,
                                env=dict(os.environ,RETRO_FPS_DEPTH_OCCUPANCY_PROBE='1'))
            detail=(proc.stderr or '')[-700:]
            ok=proc.returncode==0 and valid_bmp(target) and 'DEPTH_OCCUPANCY_PROBE: clear=' in detail
            result['depth_occupancy_probes'].append({'image':name,'source_image':item['image'],
                'ok':ok,'returncode':proc.returncode,'detail':detail,
                'sha256':hashlib.sha256(target.read_bytes()).hexdigest() if ok else None})
        except (OSError,subprocess.TimeoutExpired) as exc:
            result['depth_occupancy_probes'].append({'image':name,'source_image':item['image'],'ok':False,'detail':str(exc)})
    result['depth_occupancy_status']='CAPTURED' if len(result['depth_occupancy_probes'])==4 and all(p['ok'] for p in result['depth_occupancy_probes']) else 'INCOMPLETE'
    # v2.59.308: same four poses, depth/roof-ray samples from actual renderer.
    # Preserve raw sample logs so ownership hypotheses can be audited later.
    result['roof_ray_probes']=[]
    for item in result['upward_captures']:
        if not item['ok']:continue
        name=item['image'].replace('.bmp','_roof_ray_probe.bmp')
        target=output/name
        cmd=[str(exe),'--seed',str(seed),'--capture',str(target.resolve()),
             '--capture-cathedral-room',str(item['room']),
             '--capture-yaw-deg',str(item['yaw']),'--capture-pitch-deg','38']
        if target.exists():target.unlink()
        try:
            proc=subprocess.run(cmd,cwd=exe.parent,capture_output=True,text=True,timeout=35,
                                env=dict(os.environ,RETRO_FPS_ROOF_RAY_PROBE='1',RETRO_FPS_ROOF_TILE_AUDIT='1',RETRO_FPS_WALL_AUDIT='1'))
            raw=proc.stderr or ''
            log=output/name.replace('.bmp','.txt')
            log.write_text('\n'.join(line for line in raw.splitlines() if line.startswith(('ROOF_RAY_','ROOF_TILE_')))+'\n',encoding='utf-8')
            samples=[line for line in raw.splitlines() if line.startswith('ROOF_RAY_SAMPLE:')]
            ok=proc.returncode==0 and valid_bmp(target) and len(samples)==72 and 'ROOF_RAY_SUMMARY:' in raw
            result['roof_ray_probes'].append({'image':name,'log':log.name,'source_image':item['image'],
                'ok':ok,'returncode':proc.returncode,'samples':len(samples),
                'sha256':hashlib.sha256(target.read_bytes()).hexdigest() if ok else None})
        except (OSError,subprocess.TimeoutExpired) as exc:
            result['roof_ray_probes'].append({'image':name,'source_image':item['image'],'ok':False,'detail':str(exc)})
    result['roof_ray_status']='CAPTURED' if len(result['roof_ray_probes'])==4 and all(p['ok'] for p in result['roof_ray_probes']) else 'INCOMPLETE'
    result['upward_status']='CAPTURED' if len(result['upward_captures'])==4 and all(c['ok'] for c in result['upward_captures']) else 'INCOMPLETE'
    result['status']='CAPTURED' if len(selected)==2 and len(result['captures'])==8 and all(c['ok'] for c in result['captures']) and result['upward_status']=='CAPTURED' else 'INCOMPLETE'
    result['coverage']={'expected_views':8,'valid_views':sum(bool(c['ok']) for c in result['captures']),
                        'doorway_priority':True,'visual_approval':'NOT_VERIFIED'}
    (output/'cathedral_multiview_manifest.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
    return result

if __name__=='__main__':
    a=argparse.ArgumentParser();a.add_argument('--exe',type=Path,required=True);a.add_argument('--geometry',type=Path,required=True);a.add_argument('--reports',type=Path,required=True);a.add_argument('--seed',type=int,default=18484)
    args=a.parse_args();result=capture(args.exe.resolve(),args.geometry.resolve(),args.reports.resolve(),args.seed)
    print('CATHEDRAL MULTIVIEW:',result['status'],'captures=',len(result['captures']))
    raise SystemExit(0 if result['status']=='CAPTURED' else 1)
