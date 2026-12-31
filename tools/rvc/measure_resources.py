"""Opt-in CPU/RAM and NVIDIA adapter GPU/VRAM diagnostic. No recording or upload."""
import argparse
import csv
import json
import math
import shutil
import subprocess
import time

def gpu_sample():
    exe=shutil.which("nvidia-smi")
    if not exe:return None
    try:
        result=subprocess.run([exe,"--query-gpu=index,utilization.gpu,memory.used,memory.total","--format=csv,noheader,nounits"],
            capture_output=True,text=True,timeout=3,check=True)
        rows=[]
        for row in csv.reader(result.stdout.splitlines()):
            index,util,used,total=map(lambda v:int(v.strip()),row)
            if index<0 or not 0<=util<=100 or not 0<=used<=total: return None
            rows.append(dict(adapter=index,gpu_percent=util,vram_used_mib=used,vram_total_mib=total))
        return rows or None
    except (OSError,ValueError,subprocess.SubprocessError):return None

def measure(pids,seconds,interval,output):
    import psutil
    processes={}
    for pid in pids:
        p=psutil.Process(pid)
        processes[pid]=(p,p.create_time())
        p.cpu_percent()
    psutil.cpu_percent()
    start=time.monotonic()
    with open(output,"x",encoding="utf-8") as f:
        while True:
            time.sleep(min(interval,max(0,seconds-(time.monotonic()-start))))
            elapsed=time.monotonic()-start
            ram=psutil.virtual_memory()
            items={}
            for pid,(p,created) in processes.items():
                try:
                    if p.create_time()!=created or not p.is_running():raise psutil.NoSuchProcess(pid)
                    items[str(pid)]=dict(cpu_percent_total=round(p.cpu_percent()/max(1,psutil.cpu_count() or 1),3),
                                         rss_mib=round(p.memory_info().rss/1024**2,3))
                except (psutil.NoSuchProcess,psutil.AccessDenied):items[str(pid)]=None
            entry=dict(elapsed_s=round(elapsed,3),system_cpu_percent=psutil.cpu_percent(),ram_available_mib=round(ram.available/1024**2,3),processes=items,nvidia_adapters=gpu_sample())
            f.write(json.dumps(entry)+"\n");f.flush()
            if elapsed>=seconds:break

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--pid",type=int,action="append",required=True)
    p.add_argument("--seconds",type=int,default=1800)
    p.add_argument("--interval",type=float,default=5)
    p.add_argument("--output",required=True)
    a=p.parse_args()
    if not 1<=len(a.pid)<=16 or any(n<=0 for n in a.pid) or not 1<=a.seconds<=3600 or not math.isfinite(a.interval) or not 1<=a.interval<=60:
        p.error("Invalid PID, duration or interval.")
    measure(sorted(set(a.pid)),a.seconds,a.interval,a.output)

if __name__=="__main__":main()
