"""Report room-by-room roof submission, never claim screenshot visibility."""
import csv,json,sys,collections,pathlib
source=pathlib.Path(sys.argv[1]) if len(sys.argv)>1 else pathlib.Path('reports/sector_architecture_primitives.csv')
target=pathlib.Path(sys.argv[2]) if len(sys.argv)>2 else pathlib.Path('reports/roof_visibility_audit.json')
counts=collections.Counter();room_pass=collections.defaultdict(collections.Counter);invalid=0
if source.exists():
 with source.open(newline='',encoding='utf-8') as f:
  for row in csv.DictReader(f):
   try:
    room=int(row['room']); tag=row['render_pass'];counts[tag]+=1;room_pass[str(room)][tag]+=1
   except (ValueError,KeyError):invalid+=1
result={'status':'SUBMISSION_AUDIT_NOT_PIXEL_VISIBILITY','source_exists':source.exists(),'render_pass_totals':dict(counts),'room_pass_counts':{k:dict(v) for k,v in sorted(room_pass.items(),key=lambda x:int(x[0]))},'invalid_rows':invalid,'limitation':'Geometry submitted to GL can be occluded, culled, unlit, or outside the camera. Only Windows screenshot comparison verifies visible change.'}
target.parent.mkdir(parents=True,exist_ok=True);target.write_text(json.dumps(result,indent=2)+'\n');print('ROOF AUDIT',target)
