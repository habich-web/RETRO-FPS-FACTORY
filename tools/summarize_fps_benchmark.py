"""Summarize real-game FPS samples using only fields the benchmark records."""
import argparse, csv, json, math
from pathlib import Path
from itertools import islice
from statistics import median

REQUIRED={'elapsed_s','frames','average_fps','average_render_submit_ms','average_swap_wait_ms'}
EXTENDED={'average_frame_ms','max_frame_ms','frames_over_33ms','frames_over_50ms','max_render_submit_ms',
          'average_gl_submissions','max_gl_submissions','average_architectural_primitives',
          'max_architectural_primitives'}

def summarize(path):
    with Path(path).open(newline='',encoding='utf-8-sig') as stream:
        reader=csv.DictReader(stream)
        header=reader.fieldnames or []
        fields=set(header)
        if len(fields)!=len(header) or any(not name.strip() for name in header):
            raise ValueError('duplicate or empty benchmark column')
        rows=list(islice(reader,10001))
        if len(rows)>10000: raise ValueError('too many benchmark windows')
    if len(rows)<5 or not REQUIRED.issubset(fields):
        raise ValueError('need at least five complete five-second samples')
    has_extended=EXTENDED.issubset(fields)
    if fields.intersection(EXTENDED) and not has_extended:
        raise ValueError('incomplete extended renderer metrics')
    elapsed=frames=0; sample_fps=[]; submit_total=swap_total=0.0
    slow_counts={'frames_over_33ms':0,'frames_over_50ms':0}
    extended_totals={key:0.0 for key in ('average_frame_ms',
      'average_gl_submissions','average_architectural_primitives')}
    extended_max={key:0.0 for key in ('max_frame_ms','max_render_submit_ms',
      'max_gl_submissions','max_architectural_primitives')}
    for row in rows:
        if None in row or None in row.values():
            raise ValueError('benchmark row width differs from header')
        keys=REQUIRED| (EXTENDED if has_extended else set())
        values={key:float(row[key]) for key in keys}
        if not all(math.isfinite(v) for v in values.values()):
            raise ValueError('nonfinite benchmark value')
        seconds,count=values['elapsed_s'],values['frames']
        if seconds<=0 or count<=0 or not count.is_integer() or values['average_fps']<=0:
            raise ValueError('invalid sample duration, frame count, or FPS')
        # The producer computes FPS from the same frame count and duration;
        # the C++ stream rounds both decimals to six significant digits.
        if not math.isclose(values['average_fps'], count/seconds, rel_tol=2e-5):
            raise ValueError('sample FPS does not match frame count and duration')
        if values['average_render_submit_ms']<0 or values['average_swap_wait_ms']<0:
            raise ValueError('negative renderer timing')
        if has_extended:
            for key in EXTENDED-{'max_frame_ms','max_render_submit_ms','max_gl_submissions','max_architectural_primitives'}:
                if values[key]<0 or (key.startswith('frames_over_') and not values[key].is_integer()):
                    raise ValueError('invalid extended renderer metric')
            for key in extended_max:
                if values[key]<0: raise ValueError('negative extended maximum')
            if values['frames_over_50ms']>values['frames_over_33ms'] or values['frames_over_33ms']>count:
                raise ValueError('slow-frame counts exceed sample frame count')
            if values['average_frame_ms']<=0 or values['max_frame_ms']<values['average_frame_ms']:
                raise ValueError('invalid average or maximum frame time')
            if values['max_render_submit_ms']<values['average_render_submit_ms']:
                raise ValueError('maximum render-submit time is below its average')
            for key,average in (('max_gl_submissions','average_gl_submissions'),
                                ('max_architectural_primitives','average_architectural_primitives')):
                if not values[key].is_integer():
                    raise ValueError('maximum renderer counts must be integers')
                if values[key]<values[average]:
                    raise ValueError('maximum renderer count is below its average')
        n=int(count); elapsed+=seconds; frames+=n; sample_fps.append(values['average_fps'])
        submit_total+=values['average_render_submit_ms']*n
        swap_total+=values['average_swap_wait_ms']*n
        if has_extended:
            for key in slow_counts: slow_counts[key]+=int(values[key])
            for key in extended_totals: extended_totals[key]+=values[key]*n
            for key in extended_max: extended_max[key]=max(extended_max[key],values[key])
    if not all(math.isfinite(v) for v in (elapsed,submit_total,swap_total,*extended_totals.values())):
        raise ValueError('nonfinite benchmark aggregate')
    if elapsed<24 or frames<50:
        raise ValueError('benchmark shorter than 24 seconds or fewer than 50 frames')
    ordered=sorted(sample_fps); p10=ordered[max(0,math.ceil(len(ordered)*.10)-1)]
    result={'samples':len(rows),'elapsed_seconds':round(elapsed,3),'frames':frames,
      'weighted_average_fps':round(frames/elapsed,3),
      'median_five_second_sample_fps':round(median(sample_fps),3),
      'lowest_five_second_sample_fps':round(min(sample_fps),3),
      'p10_five_second_sample_fps':round(p10,3),
      'average_render_submit_ms':round(submit_total/frames,3),
      'average_swap_wait_ms':round(swap_total/frames,3),
      'average_frame_ms':round(extended_totals['average_frame_ms']/frames,3) if has_extended else None,
      'max_frame_ms':round(extended_max['max_frame_ms'],3) if has_extended else None,
      'one_percent_low_fps':None,
      'note':'Samples are aggregate windows. 1% lows and true frame-time percentiles require per-frame samples.'}
    if has_extended:
        result.update({
          'frames_over_33ms':slow_counts['frames_over_33ms'],
          'frames_over_50ms':slow_counts['frames_over_50ms'],
          'max_render_submit_ms':round(extended_max['max_render_submit_ms'],3),
          'average_gl_submissions_per_frame':round(extended_totals['average_gl_submissions']/frames,3),
          'max_gl_submissions_per_frame':int(extended_max['max_gl_submissions']),
          'average_architectural_primitives_per_frame':round(extended_totals['average_architectural_primitives']/frames,3),
          'max_architectural_primitives_per_frame':int(extended_max['max_architectural_primitives'])})
    return result

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('csv_path',type=Path); parser.add_argument('--json-output',type=Path)
    args=parser.parse_args(); result=summarize(args.csv_path)
    rendered=json.dumps(result,indent=2,allow_nan=False)+'\n'
    output=args.json_output or args.csv_path.with_name('fps_summary.json')
    output.write_text(rendered,encoding='utf-8'); print(rendered,end='')

if __name__=='__main__': main()
