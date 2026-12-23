"""Repeated search benchmark; run with Flask stopped. Windows peak working set via psutil; Linux peak RSS via GNU time."""
import argparse, csv, os, re, subprocess, sys, tempfile, time
from pathlib import Path
from statistics import median
ROOT = Path(__file__).resolve().parents[1]

def run_measured(cmd):
    """Return process output and peak resident memory in MiB."""
    if sys.platform.startswith('linux') and Path('/usr/bin/time').exists():
        r = subprocess.run(['/usr/bin/time', '-f', 'PEAK_KIB=%M', *cmd],
                           capture_output=True, text=True, check=True, timeout=600)
        peak = re.search(r'PEAK_KIB=(\d+)', r.stderr)
        return r, float(peak[1])/1024 if peak else ''
    try:
        import psutil
    except ImportError:
        return subprocess.run(cmd, capture_output=True, text=True, check=True, timeout=600), ''
    peak = None
    with tempfile.TemporaryFile(mode='w+b') as stdout, tempfile.TemporaryFile(mode='w+b') as stderr:
        with subprocess.Popen(cmd, stdout=stdout, stderr=stderr) as child:
            deadline = time.monotonic() + 600
            try:
                proc = psutil.Process(child.pid)
                while True:
                    try:
                        info = proc.memory_info()
                        # Windows exposes the OS-recorded peak working set.
                        value = getattr(info, 'peak_wset', info.rss)
                        peak = max(peak or 0, value)
                    except (psutil.NoSuchProcess, psutil.AccessDenied):
                        pass
                    if child.poll() is not None:
                        break
                    if time.monotonic() >= deadline:
                        raise subprocess.TimeoutExpired(cmd, 600)
                    time.sleep(0.002)
            except psutil.NoSuchProcess:
                child.wait(timeout=600)
            except BaseException:
                child.kill()
                child.wait()
                raise
            stdout.seek(0); stderr.seek(0)
            r = subprocess.CompletedProcess(cmd, child.returncode,
                stdout.read().decode(errors='replace'), stderr.read().decode(errors='replace'))
            r.check_returncode()
    return r, peak/1048576 if peak else ''

def main():
    p=argparse.ArgumentParser()
    p.add_argument('--size', type=int, default=1000)
    p.add_argument('--repeats', type=int, default=5)
    a=p.parse_args()
    if not 2<=a.size<=10000 or not 3<=a.repeats<=20: p.error('size 2..10000; repeats 3..20')
    exe=ROOT/('serial_proto.exe' if os.name=='nt' else 'serial_proto')
    if not exe.exists(): raise SystemExit('Build serial_proto first')
    out=ROOT/'scripts'/'docs'; out.mkdir(parents=True,exist_ok=True)
    raw=[]; configs=[('bfs',1),('omp',1),('omp',2),('omp',4),('omp',8)]
    with tempfile.TemporaryDirectory() as tmp:
        maze=Path(tmp)/'maze.txt'
        subprocess.run([str(exe),'gen',str(a.size),str(a.size),str(maze)],check=True)
        for rep in range(a.repeats+1):
            for algo,n in configs[rep%len(configs):]+configs[:rep%len(configs)]:
                cmd=[str(exe),'run',str(maze),algo,'0','0',str(a.size-1),str(a.size-1),str(n)]
                r, peak = run_measured(cmd)
                m=re.search(r'dist=(-?\d+) visited=(\d+) time_ms=([\d.eE+-]+)',r.stdout)
                if not m or int(m[1])!=2*(a.size-1): raise RuntimeError('Unexpected result: '+r.stdout)
                if rep:
                    raw.append(dict(run=rep,size=a.size,algorithm=algo,threads=n,distance=int(m[1]),visited=int(m[2]),time_ms=float(m[3]),peak_mib=peak))
                    print(raw[-1],flush=True)
    base=median(r['time_ms'] for r in raw if r['algorithm']=='bfs'); summary=[]
    for algo,n in configs:
        group=[r for r in raw if (r['algorithm'],r['threads'])==(algo,n)]
        times=[r['time_ms'] for r in group]; med=median(times); speed=base/med if med else None
        peaks=[r['peak_mib'] for r in group if r['peak_mib']!='']
        summary.append(dict(algorithm=algo,threads=n,median_ms=med,min_ms=min(times),max_ms=max(times),speedup=speed,efficiency_pct=100*speed/n if speed is not None else '',peak_mib=max(peaks) if peaks else ''))
    for name,rows in [('runs',raw),('summary',summary)]:
        with (out/f'extended_{a.size}_{name}.csv').open('w',newline='') as f:
            w=csv.DictWriter(f,fieldnames=rows[0]); w.writeheader(); w.writerows(rows)
    print('Summary:',summary)
    print('Memory: peak resident working set (MiB); sampled fallback where OS peak is unavailable.')
    try:
        import matplotlib; matplotlib.use('Agg')
        import matplotlib.pyplot as plt
        labels=[f"{r['algorithm']} {r['threads']}" for r in summary]
        for key in ('median_ms','speedup','efficiency_pct','peak_mib'):
            if any(r[key] in ('',None) for r in summary): continue
            fig,ax=plt.subplots(); ax.bar(labels,[r[key] for r in summary]); ax.set_ylabel('Peak RAM (MiB)' if key == 'peak_mib' else key); fig.tight_layout(); fig.savefig(out/f'extended_{a.size}_{key}.png'); plt.close(fig)
    except ImportError: print('CSV saved; matplotlib unavailable')
    if not any(r['peak_mib']!='' for r in raw): print('Peak RAM unavailable on this platform; use Windows Task Manager or a separate process monitor.')
if __name__=='__main__': main()
