"""Summarize fresh real-game FPS samples without inventing 1% lows."""
import argparse, csv, json, math
from pathlib import Path
from statistics import median

REQUIRED={'elapsed_s','frames','average_fps','average_frame_ms','max_frame_ms','frames_over_33ms','frames_over_50ms'}

def summarize(path):
    with Path(path).open(newline='',encoding='utf-8-sig') as stream:
        rows=list(csv.DictReader(stream))
    if len(rows)<5 or not REQUIRED.issubset(rows[0]):
        raise ValueError('need at least five complete five-second samples')
    elapsed=frames=slow33=slow50=0
    sample_fps=[]; max_frame_ms=0.0
    for row in rows:
        values={key:float(row[key]) for key in REQUIRED}
        if not all(math.isfinite(v) for v in values.values()):
            raise ValueError('nonfinite benchmark value')
        seconds,count=values['elapsed_s'],values['frames']
        if seconds<=0 or count<=0 or not count.is_integer():
            raise ValueError('invalid sample duration or frame count')
        if any(values[k]<=0 for k in ('average_fps','average_frame_ms','max_frame_ms')):
            raise ValueError('frame timing and FPS values must be positive')
        over33,over50=values['frames_over_33ms'],values['frames_over_50ms']
        if not over33.is_integer() or not over50.is_integer() or over50<0 or over50>over33 or over33>count:
            raise ValueError('invalid slow-frame counters')
        elapsed+=seconds; frames+=int(count); slow33+=int(over33); slow50+=int(over50)
        sample_fps.append(values['average_fps']); max_frame_ms=max(max_frame_ms,values['max_frame_ms'])
    if elapsed<24 or frames<50:
        raise ValueError('benchmark shorter than 24 seconds or fewer than 50 frames')
    ordered=sorted(sample_fps); p10=ordered[max(0,math.ceil(len(ordered)*.10)-1)]
    return {'samples':len(rows),'elapsed_seconds':round(elapsed,3),'frames':frames,
      'weighted_average_fps':round(frames/elapsed,3),
      'median_five_second_sample_fps':round(median(sample_fps),3),
      'lowest_five_second_sample_fps':round(min(sample_fps),3),
      'p10_five_second_sample_fps':round(p10,3),
      'maximum_observed_frame_ms':round(max_frame_ms,3),
      'frames_over_33ms':slow33,'frames_over_50ms':slow50,
      'share_over_33ms_percent':round(100*slow33/frames,3),
      'share_over_50ms_percent':round(100*slow50/frames,3),
      'one_percent_low_fps':None,
      'note':'1% lows require per-frame timing data; five-second averages are not a substitute.'}

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('csv_path',type=Path); parser.add_argument('--json-output',type=Path)
    args=parser.parse_args(); result=summarize(args.csv_path)
    rendered=json.dumps(result,indent=2)+'\n'
    output=args.json_output or args.csv_path.with_name('fps_summary.json')
    output.write_text(rendered,encoding='utf-8'); print(rendered,end='')

if __name__=='__main__': main()
