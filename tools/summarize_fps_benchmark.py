"""Summarize real-game FPS samples using only fields the benchmark records."""
import argparse, csv, json, math
from pathlib import Path
from statistics import median

REQUIRED={'elapsed_s','frames','average_fps','average_render_submit_ms','average_swap_wait_ms'}

def summarize(path):
    with Path(path).open(newline='',encoding='utf-8-sig') as stream:
        rows=list(csv.DictReader(stream))
    if len(rows)<5 or not rows or not REQUIRED.issubset(rows[0]):
        raise ValueError('need at least five complete five-second samples')
    elapsed=frames=0; sample_fps=[]; submit=[]; swap=[]
    for row in rows:
        values={key:float(row[key]) for key in REQUIRED}
        if not all(math.isfinite(v) for v in values.values()):
            raise ValueError('nonfinite benchmark value')
        seconds,count=values['elapsed_s'],values['frames']
        if seconds<=0 or count<=0 or not count.is_integer() or values['average_fps']<=0:
            raise ValueError('invalid sample duration, frame count, or FPS')
        if values['average_render_submit_ms']<0 or values['average_swap_wait_ms']<0:
            raise ValueError('negative renderer timing')
        elapsed+=seconds; frames+=int(count); sample_fps.append(values['average_fps'])
        submit.append(values['average_render_submit_ms']); swap.append(values['average_swap_wait_ms'])
    if elapsed<24 or frames<50:
        raise ValueError('benchmark shorter than 24 seconds or fewer than 50 frames')
    ordered=sorted(sample_fps); p10=ordered[max(0,math.ceil(len(ordered)*.10)-1)]
    return {'samples':len(rows),'elapsed_seconds':round(elapsed,3),'frames':frames,
      'weighted_average_fps':round(frames/elapsed,3),
      'median_five_second_sample_fps':round(median(sample_fps),3),
      'lowest_five_second_sample_fps':round(min(sample_fps),3),
      'p10_five_second_sample_fps':round(p10,3),
      'average_render_submit_ms':round(sum(submit)/len(submit),3),
      'average_swap_wait_ms':round(sum(swap)/len(swap),3),
      'max_frame_ms':None,'one_percent_low_fps':None,
      'note':'The CSV records aggregate five-second samples only. Per-frame maximums and 1% lows are unavailable.'}

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('csv_path',type=Path); parser.add_argument('--json-output',type=Path)
    args=parser.parse_args(); result=summarize(args.csv_path)
    rendered=json.dumps(result,indent=2)+'\\n'
    output=args.json_output or args.csv_path.with_name('fps_summary.json')
    output.write_text(rendered,encoding='utf-8'); print(rendered,end='')

if __name__=='__main__': main()
