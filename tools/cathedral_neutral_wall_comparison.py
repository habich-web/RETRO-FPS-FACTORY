"""Compare fixed-camera normal and neutral-basalt captures (no external dependencies)."""
from pathlib import Path
import importlib.util
import json
import sys
HERE=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('cathedral_visual_audit',HERE/'cathedral_visual_audit.py')
audit=importlib.util.module_from_spec(spec)
spec.loader.exec_module(audit)
def analyze(folder):
 folder=Path(folder)
 normal=folder/'cathedral_room27_junction.bmp'
 neutral=folder/'cathedral_room27_junction_neutral_basalt.bmp'
 if not normal.is_file() or not neutral.is_file():
  raise FileNotFoundError('Matching normal/neutral basalt images required')
 a=audit.audit(normal,neutral)
 b=audit.audit(neutral,normal)
 # Count green pixels that specifically disappear or appear when the basalt
 # texture is disabled. A global percent difference alone is not attribution.
 na=audit.read_bmp(normal); nb=audit.read_bmp(neutral)
 if (na[2],na[3])!=(nb[2],nb[3]):
  raise ValueError('Capture dimensions differ; comparison invalid')
 gone=appeared=unchanged_green=0
 for y in range(0,na[3],3):
  for x in range(0,na[2],3):
   def pixel(v):
    d,off,w,h,stride,top=v
    k=off+(y if top else h-1-y)*stride+3*x
    return d[k:k+3]
   bn,gn,rn=pixel(na); bt,gt,rt=pixel(nb)
   old=gn>=70 and gn>rn*1.32 and gn>bn*1.15
   new=gt>=70 and gt>rt*1.32 and gt>bt*1.15
   gone+=int(old and not new)
   appeared+=int(new and not old)
   unchanged_green+=int(old and new)
 count=a['sampled_pixels']
 report={'normal_green_percent':a['green_percent'],
         'neutral_basalt_green_percent':b['green_percent'],
         'green_percentage_point_difference':round(a['green_percent']-b['green_percent'],3),
         'green_removed_by_neutral_texture_percent':round(100*gone/count,3),
         'green_appearing_with_neutral_texture_percent':round(100*appeared/count,3),
         'green_persistent_in_both_percent':round(100*unchanged_green/count,3),
         'changed_percent':a['changed_percent'],
         'interpretation':'Matched pixels isolate green removed, persistent, or newly exposed by neutral basalt rendering. Occlusion and state effects can still confound causality; this is not proof of a material defect.'}
 (folder/'cathedral_neutral_wall_comparison.json').write_text(json.dumps(report,indent=2)+'\n')
 print('NEUTRAL BASALT COMPARISON:',json.dumps(report))
 return report
if __name__=='__main__':analyze(sys.argv[1])
