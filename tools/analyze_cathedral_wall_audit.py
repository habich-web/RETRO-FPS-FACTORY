#!/usr/bin/env python3
"""Summarize a v2.150 cathedral wall audit; stdlib only."""
import argparse,csv,collections,math,pathlib,json

def analyze(path, json_output=None):
    rows=list(csv.DictReader(path.open(newline='',encoding='utf-8-sig')))
    if not rows: raise ValueError('Wall audit contains no rows')
    required={'room','role','effective_texture','gothic_context','material','width','max_height','uv_axis','uv_start','uv_end'}
    if not required.issubset(rows[0]): raise ValueError('Missing audit columns: '+', '.join(sorted(required-set(rows[0]))))
    by_role=collections.Counter(); by_texture=collections.Counter(); by_room=collections.Counter(); warnings=[]
    by_room_role=collections.Counter(); gothic_by_role=collections.Counter(); wall_ids=collections.defaultdict(set)
    for i,row in enumerate(rows,2):
        by_role[(row['role'],row['effective_texture'])]+=1
        by_texture[row['effective_texture']]+=1
        by_room[row['room']]+=1
        by_room_role[(row['room'],row['role'])]+=1
        if row['gothic_context']=='1': gothic_by_role[(row['role'],row['effective_texture'])]+=1
        wall_ids[row['room']].add(row['wall'] if 'wall' in row else '?')
        try:
            width=float(row['width']); u0=float(row['uv_start']); u1=float(row['uv_end'])
            if not all(map(math.isfinite,(width,u0,u1))): warnings.append((i,'nonfinite geometry or UV'))
            if row['gothic_context']=='1' and row['effective_texture']!='basalt':warnings.append((i,'nonbasalt Gothic wall'))
            if row['effective_texture']=='basalt' and row['uv_axis']!='world_tangent':warnings.append((i,'basalt UV not world tangent'))
            if width>1e-6 and row['effective_texture']=='basalt' and abs(abs(u1-u0)-width*.32)>0.01:
                warnings.append((i,'masonry UV scale mismatch'))
        except ValueError: warnings.append((i,'malformed numeric data'))
    print('Wall submissions:',len(rows))
    print('Textures:',dict(by_texture))
    print('Largest rooms:',by_room.most_common(10))
    print('Role × texture:')
    for key,count in by_role.most_common():print(' ',key,count)
    print('Gothic role × effective texture:')
    for key,count in gothic_by_role.most_common():print(' ',key,count)
    print('Room × role (top 20):')
    for key,count in by_room_role.most_common(20):print(' ',key,count)
    print('Warnings:',len(warnings))
    for warning in warnings[:30]:print(' ',warning)
    if json_output is not None:
        report={'schema_version':1,'total_submissions':len(rows),
          'effective_textures':dict(by_texture),
          'room_counts':dict(by_room),
          'room_role_counts':[{'room':room,'role':role,'count':count} for (room,role),count in sorted(by_room_role.items())],
          'gothic_role_textures':[{'role':role,'texture':tex,'count':count} for (role,tex),count in sorted(gothic_by_role.items())],
          'distinct_wall_ids_per_room':{k:len(v) for k,v in sorted(wall_ids.items())},
          'warnings':[{'csv_line':line,'issue':issue} for line,issue in warnings]}
        json_output.parent.mkdir(parents=True,exist_ok=True)
        json_output.write_text(json.dumps(report,indent=2,sort_keys=True)+'\n',encoding='utf-8')
    return len(warnings)

if __name__=='__main__':
    ap=argparse.ArgumentParser();ap.add_argument('csv',type=pathlib.Path);ap.add_argument('--json',type=pathlib.Path,help='Write machine-readable room/pass material attribution');args=ap.parse_args()
    raise SystemExit(1 if analyze(args.csv,args.json) else 0)
