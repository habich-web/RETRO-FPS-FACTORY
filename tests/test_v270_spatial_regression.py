import json,sys,tempfile
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from cathedral_release_gate import spatial_regression
with tempfile.TemporaryDirectory() as d:
    d=Path(d); a=d/'a.json';b=d/'b.json'
    baseline={'camera':'fixed','image_dimensions':[1280,720],'grid_dimensions':[2,1], 'regions':[{'column':0,'row':0,'green_percent':10},{'column':1,'row':0,'green_percent':20}]}
    current=json.loads(json.dumps(baseline));current['regions'][1]['green_percent']=25
    a.write_text(json.dumps(current));b.write_text(json.dumps(baseline))
    assert spatial_regression(a,b)['status']=='REGRESSION'
    current['regions'][1]['green_percent']=21;a.write_text(json.dumps(current))
    assert spatial_regression(a,b)['status']=='NO_LARGE_GREEN_REGRESSION'
    current['camera']='other';a.write_text(json.dumps(current))
    assert spatial_regression(a,b)['status']=='INCOMPARABLE'
print('PASS v2.70 regional visual regression guard')
