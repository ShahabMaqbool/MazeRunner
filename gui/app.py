import os
import base64
import re
import subprocess
import tempfile
import threading
import webbrowser
from pathlib import Path
from flask import Flask, jsonify, request, send_from_directory

BASE_DIR = Path(__file__).resolve().parent.parent
GUI_DIR = Path(__file__).resolve().parent
MAZES_DIR = BASE_DIR / "mazes"
MAZES_DIR.mkdir(exist_ok=True)
INDEX_FILE = GUI_DIR / "index.html"


def find_exe(names):
    for name in names:
        candidate = BASE_DIR / name
        if candidate.exists():
            return str(candidate)
    return None


SERIAL_EXE = find_exe(["serial_proto.exe", "serial_proto"])
MPI_EXE = find_exe(["mpi_batch.exe", "mpi_batch"])

app = Flask(__name__, static_folder=str(GUI_DIR))


@app.route("/")
def index():
    if not INDEX_FILE.exists():
        return jsonify({"error": "index.html missing"}), 404
    return send_from_directory(str(GUI_DIR), "index.html")


def parse_stats_line(text):
    visited = 0
    dist = 0
    time_ms = 0.0
    m_v = re.search(r"visited=(\d+)", text)
    m_d = re.search(r"dist=(-?\d+)", text)
    m_t = re.search(r"time_ms=([0-9.eE+-]+)", text)
    if m_v:
        visited = int(m_v.group(1))
    if m_d:
        dist = int(m_d.group(1))
    if m_t:
        time_ms = float(m_t.group(1))
    return visited, dist, time_ms


def write_grid_file(grid, target_path):
    rows = len(grid)
    cols = len(grid[0]) if rows else 0
    with open(target_path, "w", encoding="utf-8") as f:
        f.write(f"{rows} {cols}\n")
        for row in grid:
            f.write("".join("1" if int(v) == 0 else "0" for v in row) + "\n")


def read_grid_file(path):
    with open(path, "r", encoding="utf-8") as f:
        parts = f.readline().split()
        if len(parts) < 2:
            return []
        rows, cols = int(parts[0]), int(parts[1])
        grid = []
        for _ in range(rows):
            line = f.readline().strip()
            if not line:
                break
            grid.append([1 if ch == "0" else 0 for ch in line[:cols]])
        return grid


def parse_trace_file(trace_file, visited_cnt, dist):
    visited_coords = []
    path_coords = []
    if trace_file.exists():
        with open(trace_file, "r", encoding="utf-8") as f:
            hdr = f.readline().split()
            if len(hdr) >= 3:
                dist = int(hdr[0])
                visited_cnt = int(hdr[1])
                path_len = int(hdr[2])
                v_num = int(f.readline().strip() or "0")
                for _ in range(v_num):
                    r, c = map(int, f.readline().split())
                    visited_coords.append([r, c])
                for _ in range(path_len):
                    r, c = map(int, f.readline().split())
                    path_coords.append([r, c])
    return visited_cnt, dist, visited_coords, path_coords


@app.post("/api/gen")
def api_gen():
    if not SERIAL_EXE:
        return jsonify({"error": "serial_proto.exe not found in repo root"}), 404
    data = request.get_json(force=True)
    size = int(data.get("size", 41))
    out_file = MAZES_DIR / f"web_{size}.txt"
    try:
        subprocess.run([SERIAL_EXE, "gen", str(size), str(size), str(out_file)], check=True)
        grid = read_grid_file(out_file)
        return jsonify({"mazePath": str(out_file.relative_to(BASE_DIR)), "grid": grid})
    except subprocess.CalledProcessError as e:
        return jsonify({"error": str(e)}), 500


@app.post("/api/run")
def api_run():
    if not SERIAL_EXE:
        return jsonify({"error": "serial_proto.exe not found in repo root"}), 404
    data = request.get_json(force=True)
    algo = data.get("algo", "astar")
    threads = int(data.get("threads", 4))
    start = data.get("start", {"r": 1, "c": 1})
    goal = data.get("goal", {"r": 1, "c": 1})
    grid = data.get("grid")

    with tempfile.TemporaryDirectory() as tmp:
        maze_file = Path(tmp) / "input.txt"
        trace_file = Path(tmp) / "trace.txt"
        if grid:
            write_grid_file(grid, maze_file)
        else:
            maze_file = BASE_DIR / data.get("mazePath", "mazes/50.txt")

        cmd = [
            SERIAL_EXE, "run", str(maze_file), algo,
            str(start["r"]), str(start["c"]),
            str(goal["r"]), str(goal["c"]),
            str(threads),
            "--trace", str(trace_file),
        ]

        try:
            proc = subprocess.run(cmd, capture_output=True, text=True, check=True)
            raw = proc.stdout.strip()
            visited_cnt, dist, time_ms = parse_stats_line(raw)
            visited_cnt, dist, visited_coords, path_coords = parse_trace_file(
                trace_file, visited_cnt, dist
            )

            return jsonify({
                "raw": raw,
                "visitedCount": visited_cnt,
                "dist": dist,
                "timeMs": time_ms,
                "visited": visited_coords,
                "path": path_coords,
                "found": (len(path_coords) > 0) or (dist > 0),
            })
        except subprocess.CalledProcessError as e:
            return jsonify({"error": e.stderr or str(e)}), 500


@app.post("/api/compare")
def api_compare():
    if not SERIAL_EXE:
        return jsonify({"error": "serial_proto.exe not found in repo root"}), 404
    data = request.get_json(force=True)
    start = data.get("start", {"r": 1, "c": 1})
    goal = data.get("goal", {"r": 1, "c": 1})
    grid = data.get("grid")
    results = {}

    with tempfile.TemporaryDirectory() as tmp:
        maze_file = Path(tmp) / "input.txt"
        write_grid_file(grid, maze_file)

        for algo in ["bfs", "dijkstra", "astar"]:
            trace_file = Path(tmp) / f"trace_{algo}.txt"
            cmd = [
                SERIAL_EXE, "run", str(maze_file), algo,
                str(start["r"]), str(start["c"]),
                str(goal["r"]), str(goal["c"]), "1", "--trace", str(trace_file),
            ]
            proc = subprocess.run(cmd, capture_output=True, text=True, check=True)
            visited_cnt, dist, time_ms = parse_stats_line(proc.stdout.strip())
            visited_cnt, dist, visited_coords, path_coords = parse_trace_file(
                trace_file, visited_cnt, dist
            )
            results[algo] = {
                "visitedCount": visited_cnt,
                "dist": dist,
                "timeMs": time_ms,
                "visited": visited_coords,
                "path": path_coords,
                "found": len(path_coords) > 0,
            }

    return jsonify(results)


@app.post("/api/mpi-batch")
def api_mpi_batch():
    if not MPI_EXE:
        return jsonify({"error": "mpi_batch.exe not found in repo root"}), 404
    data = request.get_json(force=True)
    procs = int(data.get("procs", 4))
    maze_rel = data.get("mazePath", "mazes/500.txt")
    queries_rel = data.get("queriesPath", "mazes/queries500.txt")
    maze_file = BASE_DIR / maze_rel
    queries_file = BASE_DIR / queries_rel
    if not maze_file.exists() or not queries_file.exists():
        return jsonify({"error": f"Missing {maze_rel} or {queries_rel}"}), 400
    try:
        count = int(data.get("count", 200))
        if not 1 <= procs <= 16 or not 1 <= count <= 10000:
            return jsonify({"error": "Invalid process or query count"}), 400
        import random
        with tempfile.TemporaryDirectory() as tmp:
            batch = Path(tmp) / "queries.txt"
            if count == 200:
                batch = queries_file
            else:
                rng = random.Random(42)
                grid = read_grid_file(maze_file)
                cells = [(r,c) for r,row in enumerate(grid) for c,v in enumerate(row) if v == 0]
                if not cells:
                    return jsonify({"error": "No open cells"}), 400
                with batch.open("w") as f:
                    for _ in range(count):
                        a,b = rng.choice(cells),rng.choice(cells)
                        f.write(f"{a[0]} {a[1]} {b[0]} {b[1]}\n")
            proc = subprocess.run(
                ["mpiexec", "-n", str(procs), MPI_EXE, str(maze_file), str(batch)],
                capture_output=True, text=True, check=True, timeout=300,
            )
        return jsonify({"output": proc.stdout.strip()})
    except Exception as e:
        return jsonify({"error": str(e)}), 500



LARGE_FILE = MAZES_DIR / "large10000.txt"
LARGE_LOCK = threading.Lock()

@app.post("/api/large")
def large():
    if not SERIAL_EXE:
        return jsonify(error="C++ engine missing"), 404
    if not LARGE_LOCK.acquire(blocking=False):
        return jsonify(error="Large operation already running"), 409
    try:
        data = request.get_json() or {}
        action = data.get("action")
        if action == "generate" or not LARGE_FILE.exists():
            subprocess.run([SERIAL_EXE, "gen", "10000", "10000", str(LARGE_FILE)], check=True, capture_output=True, timeout=300)
        if action in ("generate", "preview"):
            pixels = bytearray()
            with LARGE_FILE.open("rb") as f:
                if f.readline().split() != [b"10000", b"10000"]:
                    raise ValueError("Invalid maze dimensions")
                for r in range(10000):
                    row = f.readline().strip()
                    if len(row) != 10000:
                        raise ValueError("Invalid maze row")
                    if r % 10 == 0:
                        pixels.extend(row[::10].translate(bytes.maketrans(b"01", b"\x00\xff")))
            return jsonify(preview=base64.b64encode(pixels).decode("ascii"))
        if action != "run":
            return jsonify(error="Invalid action"), 400
        algo = data.get("algo")
        if algo not in ("bfs", "omp"):
            return jsonify(error="Large mode supports BFS and OpenMP only"), 400
        threads = max(1, min(16, int(data.get("threads", 4))))
        proc = subprocess.run([SERIAL_EXE, "run", str(LARGE_FILE), algo, "0", "0", "9999", "9999", str(threads)], check=True, capture_output=True, text=True, timeout=300)
        if not re.search(r"dist=-?\d+", proc.stdout):
            raise ValueError("Engine did not return distance")
        visited, dist, ms = parse_stats_line(proc.stdout)
        return jsonify(visitedCount=visited, dist=dist, timeMs=ms)
    except (OSError, ValueError, subprocess.SubprocessError) as e:
        return jsonify(error=str(e)), 500
    finally:
        LARGE_LOCK.release()


def open_browser(url):
    try:
        webbrowser.open_new_tab(url)
    except Exception:
        pass


if __name__ == "__main__":
    host = "127.0.0.1"
    port = 5000
    url = f"http://{host}:{port}"
    if os.environ.get("WERKZEUG_RUN_MAIN") != "true":
        timer = threading.Timer(1.0, open_browser, args=(url,))
        timer.daemon = True
        timer.start()
    app.run(host=host, port=port, debug=False)