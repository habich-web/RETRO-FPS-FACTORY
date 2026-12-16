#!/usr/bin/env python3
"""Repeatable, stdlib-only map generation benchmark (not an FPS benchmark)."""
import argparse
import json
import statistics
import sys
import time
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'generator'))
from generate import generate

def run(sizes=(25,41,65,99), seeds=range(12)):
    results=[]
    for size in sizes:
        timings=[]
        for seed in seeds:
            start=time.perf_counter()
            generate(seed,size)
            timings.append((time.perf_counter()-start)*1000)
        results.append({'size':size,'runs':len(timings),
                        'median_ms':round(statistics.median(timings),3),
                        'max_ms':round(max(timings),3)})
    return results

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--runs',type=int,default=12)
    parser.add_argument('--out',type=Path)
    args=parser.parse_args()
    if not 1<=args.runs<=10000:parser.error('--runs must be 1..10000')
    report={'benchmark':'Python level generation only','results':run(seeds=range(args.runs))}
    output=json.dumps(report,indent=2)
    if args.out:
        args.out.parent.mkdir(parents=True,exist_ok=True)
        args.out.write_text(output+'\n',encoding='utf-8')
    print(output)
