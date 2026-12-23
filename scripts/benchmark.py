"""Run from any directory after rebuilding serial_proto; outputs CSV and graphs."""
import csv, re, subprocess, tempfile
from pathlib import Path
from statistics import median
ROOT = Path(__file__).resolve().parents[1]
EXE = next(p for p in (ROOT/'serial_proto', ROOT/'serial_proto.exe') if p.exists())
OUT = ROOT/'scripts'/'docs'
OUT.mkdir(exist_ok=True)
rows = []
def run(*args):
    return subprocess.check_output([str(EXE), *map(str,args)], text=True)
def measure(maze, size, algo, threads):
    return median(float(re.search(r'time_ms=([\d.eE+-]+)',run('run',maze,algo,0,0,size-1,size-1,threads))[1]) for _ in range(3))
with tempfile.TemporaryDirectory() as tmp:
    for size in (50,100,200):
        maze = Path(tmp)/f'{size}.txt'
        run('gen',size,size,maze)
        serial = measure(maze,size,'bfs',1)
        for threads in (1,2,4,8):
            elapsed = measure(maze,size,'omp',threads)
            speedup = serial/elapsed
            rows.append(dict(size=size,threads=threads,serial_ms=serial,parallel_ms=elapsed,speedup=speedup,efficiency_pct=100*speedup/threads))
with (OUT/'benchmark.csv').open('w',newline='') as f:
    w=csv.DictWriter(f,fieldnames=rows[0]); w.writeheader(); w.writerows(rows)
try:
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    for key,label in [('parallel_ms','Time (ms)'),('speedup','Speedup'),('efficiency_pct','Efficiency (%)')]:
        fig,ax=plt.subplots()
        for size in (50,100,200):
            subset=[r for r in rows if r['size']==size]
            ax.plot([r['threads'] for r in subset],[r[key] for r in subset],marker='o',label=str(size))
        ax.set(xlabel='Threads',ylabel=label,xticks=[1,2,4,8]); ax.legend(); fig.savefig(OUT/f'{key}.png'); plt.close(fig)
except ImportError:
    print('CSV saved; install matplotlib for graphs.')
