"""Repeatable, multi-layout simulation benchmark. Not a game FPS test."""
import argparse, json, re, statistics, subprocess
from pathlib import Path

def run(exe, count, layout, frames):
    output = subprocess.check_output([str(Path(exe).resolve()), str(count), str(layout), str(frames)], text=True, timeout=90)
    m = re.search(r'milliseconds=([0-9.]+)', output)
    if not m: raise ValueError(output)
    return float(m.group(1))

def main():
    p=argparse.ArgumentParser()
    p.add_argument('candidate'); p.add_argument('--baseline'); p.add_argument('--repeats',type=int,default=5)
    p.add_argument('--frames',type=int,default=600);p.add_argument('--output',default='benchmark_matrix_v0915.json')
    args=p.parse_args()
    if not 1<=args.repeats<=50: p.error('repeats must be 1..50')
    result={'method':'wall-clock C++ simulation, not FPS','frames':args.frames,'cases':[]}
    for count in (8,24,48):
      for layout in (0,1,2):
        case={'enemies':count,'layout':layout}
        for label,exe in [('baseline',args.baseline),('candidate',args.candidate)]:
          if exe:
            samples=[run(exe,count,layout,args.frames) for _ in range(args.repeats)]
            case[label]={'samples_ms':samples,'median_ms':statistics.median(samples),'mean_ms':statistics.mean(samples)}
        if args.baseline:
          case['median_change_percent']=100*(case['candidate']['median_ms']/case['baseline']['median_ms']-1)
        result['cases'].append(case)
        print(f'{count:3} enemies layout {layout}: '+ ' '.join(f'{k}={case[k]["median_ms"]:.3f}ms' for k in ('baseline','candidate') if k in case))
    Path(args.output).write_text(json.dumps(result,indent=2)+'\n')
if __name__=='__main__':main()
