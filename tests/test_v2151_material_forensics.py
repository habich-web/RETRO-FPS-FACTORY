import csv,importlib.util,json,tempfile
from pathlib import Path
spec=importlib.util.spec_from_file_location("audit",Path(__file__).resolve().parents[1]/"tools/analyze_cathedral_wall_audit.py")
mod=importlib.util.module_from_spec(spec);spec.loader.exec_module(mod)
with tempfile.TemporaryDirectory() as td:
 p=Path(td)/"wall.csv";out=Path(td)/"out.json"
 with p.open("w",newline="") as f:
  w=csv.DictWriter(f,fieldnames=["room","wall","role","effective_texture","gothic_context","material","width","max_height","uv_axis","uv_start","uv_end"]);w.writeheader()
  w.writerow(dict(room=27,wall=2,role="solid",effective_texture="basalt",gothic_context=1,material=7,width=2,max_height=3,uv_axis="world_tangent",uv_start=0,uv_end=.64))
 assert mod.analyze(p,out)==0
 data=json.loads(out.read_text());assert data["room_role_counts"][0]["count"]==1
 assert data["gothic_role_textures"][0]["texture"]=="basalt"
 assert data["distinct_wall_ids_per_room"]["27"]==1
print("v2.151 forensic audit JSON PASS")
