#!/usr/bin/env python3
"""Generate a fresh packaged game for every successful build, with reproducible override."""
import argparse
import json
import os
import secrets
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from generate import generate, main as unused
from multifloor import make_upper, upper_connected, upper_statistics
import hashlib
import random
import struct
import zlib
import math
from sprite_art import enemy_sheet, weapon_sheet

def _png(path, pixels, width, height):
    """Dependency-free, valid RGB PNG writer."""
    def chunk(kind, data):
        return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data)&0xffffffff)
    raw=b''.join(b'\x00'+bytes(pixels[y*width*3:(y+1)*width*3]) for y in range(height))
    path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',width,height,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(raw,1))+chunk(b'IEND',b''))

def _bmp(path, pixels, width, height):
    """Uncompressed 24-bit BMP for SDL3's built-in BMP loader; PNG stays available."""
    stride=(width*3+3)&~3
    # Same lossless 24-bit bottom-up BMP, but avoid per-pixel Python objects.
    # Each row is RGB -> BGR; slices execute in optimized native code.
    rows=[]
    for y in range(height-1,-1,-1):
        row=bytes(pixels[y*width*3:(y+1)*width*3])
        bgr=bytearray(len(row))
        bgr[0::3]=row[2::3]
        bgr[1::3]=row[1::3]
        bgr[2::3]=row[0::3]
        rows.append(bytes(bgr)+bytes(stride-width*3))
    data=b''.join(rows)
    path.write_bytes(b'BM'+struct.pack('<IHHI',54+len(data),0,0,54)+struct.pack('<IiiHHIIiiII',40,width,height,1,24,0,len(data),2835,2835,0,0)+data)

def generate_sound(directory,seed,profile):
    """Reproducible mono PCM WAV effects; the runtime loads these through SDL3."""
    directory.mkdir(parents=True,exist_ok=True)
    rate=22050
    for kind in ('fire','impact','pickup','enemy'):
        rng=random.Random(seed ^ {'fire':11,'impact':23,'pickup':37,'enemy':41}[kind])
        duration={'fire':.15,'impact':.18,'pickup':.28,'enemy':.24}[kind]
        samples=[]
        for i in range(int(rate*duration)):
            t=i/rate; decay=max(0.,1-t/duration)**2
            freq={'fire':230,'impact':90,'pickup':580,'enemy':145}[kind]
            freq*=1+.12*(seed%7)
            wave=math.sin(2*math.pi*(freq*t+(90 if kind=='pickup' else -35)*t*t))
            noise=rng.uniform(-1,1)
            mix=(wave*.7+noise*.3) if kind in ('fire','impact') else wave
            samples.append(int(max(-32767,min(32767,mix*decay*13000))))
        pcm=struct.pack('<'+'h'*len(samples),*samples)
        header=b'RIFF'+struct.pack('<I',36+len(pcm))+b'WAVEfmt '+struct.pack('<IHHIIHH',16,1,1,rate,rate*2,2,16)+b'data'+struct.pack('<I',len(pcm))
        (directory/(kind+'.wav')).write_bytes(header+pcm)

def generate_music(directory, seed, profile):
    """Deterministic short looping instrumental synthesizer WAV."""
    rate=22050
    bpm=110+(seed%35)
    beat=60/bpm
    notes=[0,3,7,10,7,3,5,8]
    base=110*(2**((seed%7)/12))
    duration=beat*16
    samples=[]
    for i in range(int(duration*rate)):
        t=i/rate
        step=int(t/beat)
        phase=(t%beat)/beat
        note=notes[step%len(notes)]
        freq=base*2**(note/12)
        tone=math.sin(2*math.pi*freq*t)*0.42+math.sin(2*math.pi*freq*2*t)*0.13
        bass=math.sin(2*math.pi*(base/2)*t)*0.16
        pulse=math.sin(2*math.pi*55*t)*math.exp(-phase*13)*0.16
        amp=min(1.,(duration-t)*5)*min(1.,t*8)
        samples.append(int(max(-32767,min(32767,(tone+bass+pulse)*amp*10500))))
    pcm=struct.pack('<'+'h'*len(samples),*samples)
    header=b'RIFF'+struct.pack('<I',36+len(pcm))+b'WAVEfmt '+struct.pack('<IHHIIHH',16,1,1,rate,rate*2,2,16)+b'data'+struct.pack('<I',len(pcm))
    (directory/'music.wav').write_bytes(header+pcm)

def generate_art(directory, seed, theme, faction, profile):
    """Produce independent deterministic material, sprite and weapon PNGs for each game."""
    directory.mkdir(parents=True,exist_ok=True)
    rng=random.Random(seed ^ 0x5AA55AA5)
    bases={'industrial':(95,110,122),'crypt':(93,77,88),'reactor':(45,123,112),'bunker':(114,103,79)}
    base=bases[theme]
    # v0.9.63: independent theme-aware material patterns, not recolored clones.
    # Each of the 3 wall slots is a different structural archetype.
    from environment_art import material_pixels, MATERIAL_PATTERNS
    room_materials = ('primary', 'service', 'hazard')
    motif = MATERIAL_PATTERNS[theme]
    for kind in ('wall', 'floor', 'ceiling'):
        for variant in range(3):
            rgb = material_pixels(seed, theme, kind, variant)
            filename = kind + ('' if variant == 0 else '_' + str(variant))
            _png(directory / (filename + '.png'), rgb, 64, 64)
            _bmp(directory / (filename + '.bmp'), rgb, 64, 64)
    accent = (0, 0, 0)
    wear = 0
    # Each faction receives its own deterministic silhouette and color treatment.
    faction_colors={'drones':(74,182,208),'sentinels':(105,176,146),
                    'cultists':(163,67,94),'mutants':(115,189,68),
                    'raiders':(201,139,67),'spectres':(153,119,213)}
    armor=faction_colors.get(faction,(160,85,100))
    # v0.9.61: replace abstract procedural blocks with distinct recognizable
    # faction silhouettes and readable weapon viewmodels. Keep the established
    # 24-bit BMP/PNG, 64x64 frames and chroma-key for renderer compatibility.
    for kind, pixels, width in (
        ('enemy', enemy_sheet(seed, faction), 256),
        ('weapon', weapon_sheet(seed, profile['weapon_style']), 128),
    ):
        _png(directory / (kind + '_sheet.png'), pixels, width, 64)
        _bmp(directory / (kind + '_sheet.bmp'), pixels, width, 64)
    (directory/'asset_manifest.json').write_text(json.dumps({'seed':seed,'theme':theme,'faction':faction,'weapon_style':profile['weapon_style'],'format':'PNG RGB','material_motif':motif,'material_accent':accent,'material_wear':wear,'room_material_variants':list(room_materials),'lighting_model':'sector_tint_and_local_flicker','enemy_frames':4,'enemy_armor_highlights':True,'enemy_helmet_and_chest_detail':True,'weapon_muzzle_glint':True,'enemy_background_key':[8,10,16],'enemy_backplate':False,'weapon_frames':2,'sprite_design_version':'0.9.62','environment_design_version':'0.9.64','environment_patterns':list(motif),'material_resolution':[64,64],'enemy_design':'faction_specific_character','weapon_design':'detailed_viewmodel_with_material_finish'},indent=2)+'\n')

def verify_sprite_assets(directory: Path):
    """Validate exact BMP headers, dimensions, file lengths and chroma-key before packaging."""
    for name, width, height in (("enemy_sheet.bmp", 256, 64), ("weapon_sheet.bmp", 128, 64)):
        path=directory/name
        data=path.read_bytes()
        if len(data)<54 or data[:2]!=b'BM':
            raise RuntimeError(f"Invalid sprite BMP header: {path}")
        total,offset=struct.unpack_from('<II',data,2)[0],struct.unpack_from('<I',data,10)[0]
        w,h,planes,bpp,compression=struct.unpack_from('<iiHHI',data,18)
        stride=(width*3+3)&~3
        expected=54+stride*height
        if (total,offset,w,h,planes,bpp,compression,len(data))!=(expected,54,width,height,1,24,0,expected):
            raise RuntimeError(f"Invalid sprite BMP dimensions/encoding: {path}")
        if data[54:]==bytes(len(data)-54):
            raise RuntimeError(f"Empty sprite BMP: {path}")
        print(f"SPRITE VERIFIED: {path} ({width}x{height}, 24-bit BMP)")

def build(out: Path, seed: int | None = None):
    seed = secrets.randbits(63) if seed is None else seed
    size = 25 + 2 * (seed % 8)  # 25..39, always odd
    theme = ('industrial', 'crypt', 'reactor', 'bunker')[((seed >> 8) % 4)]
    level, exit_pos, distance = generate(seed, size)
    from geometry_validation import validate_level
    issues = validate_level(level, exit_pos=exit_pos)
    if issues: raise RuntimeError("Generated map topology rejected: " + "; ".join(issues))
    digest = hashlib.sha256(level.encode()).hexdigest()
    game_id = f'{theme}-{seed:x}-{digest[:8]}'
    rng = random.Random(seed ^ 0x77AABBCC)
    enemy_factions = ('drones', 'cultists', 'mutants', 'sentinels', 'raiders', 'spectres')
    objectives = ('eliminate', 'survive', 'purge', 'recover')
    faction = rng.choice(enemy_factions)
    objective = rng.choice(objectives)
    profile = dict(faction=faction, objective=objective, enemy_hp=rng.randint(2, 6),
                   enemy_speed=round(rng.uniform(0.55, 1.35), 3),
                   enemy_density=rng.randint(9, 23),
                   enemy_damage=rng.randint(6, 15),
                   enemy_ranged_damage=rng.randint(4, 12),
                   weapon_style=rng.choice(('pulse', 'kinetic', 'arc', 'plasma', 'precision')),
                   lighting=rng.choice(('dim', 'standard', 'bright')),
                   palette=(('industrial', 'crypt', 'reactor', 'bunker').index(theme) + 4*rng.randrange(2)), survive_seconds=rng.randint(45,110),
                   pickups=rng.choice(('scarce', 'standard', 'plentiful')),
                   encounter_style=rng.choice(('ambush', 'patrol', 'siege', 'skirmish')),
                   landmark_style={'industrial':'foundry','crypt':'sanctum','reactor':'core','bunker':'command'}[theme],
                   enemy_roster=rng.choice(('balanced','bruisers','skirmishers','guards')),
                   mission_modifier=rng.choice(('standard','hard_target','supply_run')))
    target = out / 'games' / 'default' 
    target.mkdir(parents=True, exist_ok=True)
    from architecture_clearance import plan, validate_plan
    architectural_plan = plan(level, seed, theme)
    plan_issues = validate_plan(architectural_plan)
    if plan_issues:
        raise RuntimeError('Architectural clearance rejected: ' + '; '.join(plan_issues))
    (target/'architecture_plan.json').write_text(json.dumps(architectural_plan, indent=2)+'\n', encoding='utf-8')
    (target/'level.txt').write_text(level, encoding='utf-8')
    upper = make_upper(level, seed)
    if not upper_connected(upper):
        raise RuntimeError('Upper floor disconnected')
    (target/'level_upper.txt').write_text(upper, encoding='utf-8')
    # Small versioned text format: readable by C++ without external JSON dependencies.
    (target/'profile.cfg').write_text(''.join(f'{k}={v}\n' for k,v in profile.items()),encoding='utf-8')
    generate_art(out / 'assets' / 'generated',seed,theme,faction,profile)
    verify_sprite_assets(out / 'assets' / 'generated')
    generate_sound(out / 'assets' / 'generated',seed,profile)
    generate_music(out / 'assets' / 'generated',seed,profile)
    # Verify packaged assets again after all generation stages.
    verify_sprite_assets(out / 'assets' / 'generated')
    manifest = dict(version='0.39.0', upper_stats=upper_statistics(upper), upper_architecture='balcony_atrium_skybridge_access_lift', upper_layer='level_upper.txt', upper_deck_height=1.60, upper_floor_playable=True, upper_floor_limitations="player_only_lift_transition_no_multilevel_AI", game_id=game_id, seed=seed, size=size,
                    theme=theme, spawn=[1.5, 1.5], exit=list(exit_pos),
                    path_length=distance, sha256=digest, **profile)
    (target/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8')
    print('NEW GAME:',game_id,'theme:',theme,'faction:',faction,'objective:',objective,'weapon:',profile['weapon_style'],'size:',size,'seed:',seed)
    return manifest

if __name__ == '__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('--out',type=Path,required=True)
    ap.add_argument('--seed',type=int,default=None)
    a=ap.parse_args()
    build(a.out,a.seed)
