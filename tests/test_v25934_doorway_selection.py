from pathlib import Path
import tempfile,csv,importlib.util
root=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('capture',root/'tools/capture_cathedral_views.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'rooms.csv'
 with p.open('w',newline='') as f:
  w=csv.DictWriter(f,fieldnames=['room','kind','neighbor','lintel','vault_eligible']);w.writeheader()
  for r in [{'room':1,'kind':72,'neighbor':2,'lintel':0,'vault_eligible':1},{'room':2,'kind':73,'neighbor':3,'lintel':3,'vault_eligible':1},{'room':3,'kind':72,'neighbor':-1,'lintel':0,'vault_eligible':0}]:w.writerow(r)
 assert m.select_rooms(p)==[2,1]
print('PASS: doorway and vaulted cathedral candidates prioritized')
