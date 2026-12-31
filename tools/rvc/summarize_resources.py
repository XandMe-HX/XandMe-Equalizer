"""Summarize local diagnostic JSONL; trends are signals, not proof of leaks."""
import argparse
import json
import math
import statistics
from pathlib import Path

MAX_SAMPLES=3601
MAX_LINE=65536

def number(value, maximum=None):
    return (type(value) in (int,float) and 0<=value<=10**12 and math.isfinite(value)
            and (maximum is None or value<=maximum))

def stats(values):
    if not values:return None
    ordered=sorted(values)
    return dict(count=len(values),mean=round(statistics.mean(values),3),
                p95=round(ordered[math.ceil(.95*len(ordered))-1],3),peak=round(ordered[-1],3))

def read_samples(path):
    rows=[]
    with Path(path).open('rb') as f:
        while True:
            line=f.readline(MAX_LINE+1)
            if not line:break
            if len(line)>MAX_LINE or len(rows)>=MAX_SAMPLES:raise ValueError('Diagnostic exceeds sample limit')
            try:row=json.loads(line)
            except (ValueError,RecursionError) as e:raise ValueError('Invalid JSONL sample') from e
            if (not isinstance(row,dict) or not number(row.get('elapsed_s')) or
                (rows and row['elapsed_s']<=rows[-1]['elapsed_s']) or
                not isinstance(row.get('processes'),dict) or len(row['processes'])>16):
                raise ValueError('Invalid sample structure or time')
            rows.append(row)
    if not rows:raise ValueError('No samples')
    return rows

def memory_trend(points):
    if len(points)<6 or points[-1][0]-points[0][0]<60:return None
    # Compare medians of first/last quartile; transient maxima alone are not leaks.
    n=max(1,len(points)//4)
    early=statistics.median(v for _,v in points[:n])
    late=statistics.median(v for _,v in points[-n:])
    delta=late-early
    span=statistics.mean(t for t,_ in points[-n:])-statistics.mean(t for t,_ in points[:n])
    slope=delta*60/span if span>0 else 0
    return dict(delta_mib=round(delta,3),mib_per_min=round(slope,3),
                review_growth=bool(delta>=32 and slope>=1))

def summarize(rows):
    pids=sorted({pid for row in rows for pid in row['processes']})
    if len(pids)>16:raise ValueError('Too many process IDs')
    processes={}
    for pid in pids:
        points=[];cpu=[]
        for row in rows:
            value=row['processes'].get(pid)
            if not isinstance(value,dict):continue
            if number(value.get('rss_mib')):points.append((row['elapsed_s'],value['rss_mib']))
            if number(value.get('cpu_percent_total'),100):cpu.append(value['cpu_percent_total'])
        processes[pid]=dict(rss_mib=stats([v for _,v in points]),cpu_percent_total=stats(cpu),
                            memory_trend=memory_trend(points),missing_rss_samples=len(rows)-len(points))
    adapters={}
    for row in rows:
        entries=row.get('nvidia_adapters')
        if not isinstance(entries,list):continue
        for item in entries[:16]:
            if not isinstance(item,dict) or type(item.get('adapter')) is not int or not 0<=item['adapter']<256:continue
            if not number(item.get('gpu_percent'),100) or not number(item.get('vram_used_mib')) or not number(item.get('vram_total_mib')) or not 0<item['vram_total_mib'] or item['vram_used_mib']>item['vram_total_mib']:continue
            bucket=adapters.setdefault(str(item['adapter']),([],[]))
            bucket[0].append(item['gpu_percent']);bucket[1].append(100*item['vram_used_mib']/item['vram_total_mib'])
    return dict(samples=len(rows),observed_span_s=round(rows[-1]['elapsed_s']-rows[0]['elapsed_s'],3),
                processes=processes,
                system_cpu_percent=stats([r['system_cpu_percent'] for r in rows if number(r.get('system_cpu_percent'),100)]),
                ram_available_mib=stats([r['ram_available_mib'] for r in rows if number(r.get('ram_available_mib'))]),
                nvidia_adapters={k:dict(gpu_percent=stats(v[0]),vram_percent=stats(v[1])) for k,v in adapters.items()} or None,
                note='Growth is a review signal, not a memory-leak diagnosis; GPU metrics are adapter-wide.')

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('input')
    a=p.parse_args()
    try:print(json.dumps(summarize(read_samples(a.input)),indent=2))
    except (OSError,ValueError) as e:p.error(str(e))

if __name__=='__main__':main()
