"""Conservative geometry-only doorway obstruction audit; not visual verification."""
import argparse,csv,json,math
from pathlib import Path

def scan(primitives, apertures):
    with open(apertures,newline='',encoding='utf-8-sig') as f: doors=list(csv.DictReader(f))
    with open(primitives,newline='',encoding='utf-8-sig') as f: polygons=list(csv.DictReader(f))
    hits=[]; examined=0; expected_frames=0
    for door in doors:
        try:
            room=int(door['room']); ax,ay,bx,by=(float(door[k]) for k in ('ax','ay','bx','by'))
            floor,top=float(door['floor']),float(door['top']); length=math.hypot(bx-ax,by-ay)
            if length<.001 or top<=floor:continue
        except (ValueError,KeyError):continue
        for poly in polygons:
            try:
                if int(poly['room'])!=room:continue
                if poly.get('render_pass') not in ('wall_or_portal','architectural_decoration'):continue
                points=[tuple(map(float,v.split(':'))) for v in poly['vertices'].split(';')]
                if len(points)<3:continue
            except (ValueError,KeyError):continue
            examined+=1
            # Only report coplanar faces: projecting ornament can overlap in
            # bounding-box space without blocking the actual portal.
            signed=[((x-ax)*(by-ay)-(y-ay)*(bx-ax))/length for x,y,z in points]
            if max(abs(d) for d in signed)>.025:continue
            projected=[((x-ax)*(bx-ax)+(y-ay)*(by-ay))/(length*length) for x,y,z in points]
            zs=[v[2] for v in points]
            if max(projected)<=.03 or min(projected)>=.97:continue
            if max(zs)<=floor+.08 or min(zs)>=top-.08:continue
            # Generated door jambs occupy only the first/last ~3.5% of
            # the span. The top lintel is an intentional 0.11-unit band.
            # These are expected framing, not solid aperture blockers.
            narrow_jamb=(max(projected)<=.041 or min(projected)>=.959)
            top_lintel=(min(zs)>=top-.125 and max(zs)<=top+.015)
            if narrow_jamb or top_lintel:
                expected_frames+=1
                continue
            hits.append({'room':room,'render_pass':poly['render_pass'], 'door': [ax,ay,bx,by], 'polygon_z':[min(zs),max(zs)], 'polygon_t':[min(projected),max(projected)]})
    return {'status':'DIAGNOSTIC_ONLY_NOT_VISUAL_VERIFICATION','apertures':len(doors),'polygons':len(polygons),'examined_same_room':examined,'expected_door_frames_excluded':expected_frames,'coplanar_doorway_overlap_candidates':len(hits),'candidates':hits[:100], 'limitations':'Only near-coplanar recorded faces. Cannot prove screen-space obstruction, door animation, or visual correctness.'}

def main():
    p=argparse.ArgumentParser();p.add_argument('primitives');p.add_argument('apertures');p.add_argument('--output',required=True);a=p.parse_args()
    result=scan(a.primitives,a.apertures);Path(a.output).write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8');print('DOORWAY_PRIMITIVE_AUDIT:',result['coplanar_doorway_overlap_candidates'],'candidates')
if __name__=='__main__':main()
