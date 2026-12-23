# MazeRunner — Parallel Pathfinding Engine for Maps and Games

**Course:** Parallel and Distributed Computing (CSDC-44-L)  
**Project:** 38 | Class 2 | Group 18  
**Members:** Shahab Maqbool (ITF11244), Agha Saad Bashir (ITS11197)

## Overview
MazeRunner is a browser-based application for exploring shortest paths through mazes and maps. A Python Flask server connects the browser to a C++17 pathfinding engine using serial algorithms, OpenMP and MPI.

## Features
- Maze generation up to 10,000 × 10,000 cells and PNG/JPG map import.
- Interactive start/goal selection, wall drawing, erasing, zoom and animation speed controls in normal grid mode.
- BFS, Dijkstra, A* (Manhattan heuristic), and OpenMP parallel BFS.
- Comparison of three serial algorithms; visited cells, elapsed time and path length statistics.
- OpenMP independent-query batch CLI and MPI batch mode for thousands of queries.
- Correctness tests and repeated performance measurements, including process memory.

## Installation (Windows, MSYS2 UCRT64)
Install MSYS2 and the Microsoft MPI runtime. Open the UCRT64 terminal in the project root and run:

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-msmpi mingw-w64-ucrt-x86_64-python mingw-w64-ucrt-x86_64-python-flask mingw-w64-ucrt-x86_64-python-psutil
```

Matplotlib is optional for benchmark graphs (`mingw-w64-ucrt-x86_64-python-matplotlib`). Ensure `mpiexec` is available on PATH for MPI.

## Build
```bash
g++ -O2 -std=c++17 -fopenmp src/main.cpp src/serial.cpp src/maze_gen.cpp src/bfs_omp.cpp -o serial_proto.exe
g++ -O2 -std=c++17 -fopenmp src/batch_omp.cpp src/serial.cpp src/maze_gen.cpp -o batch_omp.exe
g++ -O2 -std=c++17 -fopenmp src/mpi_batch.cpp src/serial.cpp src/maze_gen.cpp -lmsmpi -o mpi_batch.exe
g++ -O2 -std=c++17 -fopenmp tests/test_correctness.cpp src/serial.cpp src/maze_gen.cpp src/bfs_omp.cpp -o test_correctness.exe
```

## Launch the application
```bash
python gui/app.py
```
Open http://127.0.0.1:5000 in a browser. Select a grid size, generate a maze or load an image, choose start and goal, select an algorithm and click **Run Search**. Use **Compare All 3** for serial comparison and **MPI Batch** for batch processing. Clear Path resets the search display without removing walls. Large mode uses a compact preview and statistics rather than full traces.

## CLI examples
```bash
mkdir -p mazes
./serial_proto.exe gen 10000 10000 mazes/large10000.txt
./serial_proto.exe run mazes/large10000.txt bfs 0 0 9999 9999 1
./serial_proto.exe run mazes/large10000.txt omp 0 0 9999 9999 4
mpiexec -n 4 ./mpi_batch.exe mazes/500.txt mazes/queries500.txt
./test_correctness.exe
```

## Benchmarking
```bash
python scripts/benchmark_extended.py --size 1000 --repeats 5
python scripts/benchmark_extended.py --size 10000 --repeats 5
```
The script saves raw and summary CSV files in `scripts/docs/`, plus graphs when Matplotlib is installed. It reports median, minimum and maximum time, speedup relative to serial BFS, efficiency and peak resident working set (MiB), with sampled fallback where necessary.

### Observed results (five measured repetitions per configuration)
| Grid | Serial BFS median (ms) | OpenMP 4 threads median (ms) | OpenMP 4 threads peak (MiB) |
|---|---:|---:|---:|
| 1000 × 1000 | 38.759 | 358.896 | 9.258 |
| 10000 × 10000 | 5433.97 | 5809.70 | 481.469 |

Both engines returned the expected distance of 19,998 edges on the large generated maze. The supplied correctness-test screenshot reports all tests passed. Parallel BFS was slower in these repeated runs; synchronization, frontier size and memory traffic are plausible causes, not separately measured causes. MPI was demonstrated with 2,000 queries and four processes on a 501 × 501 grid.

## Limitations and remaining verification
- Large-grid mode does not provide full search animation, path overlay or manual editing.
- The latest repeated benchmark covers two input sizes and 1/2/4 OpenMP threads; extend to three sizes and eight threads/processes for the instructor's full evaluation requirement.
- Peak memory is for the measured engine process, not total browser/server/system RAM.
- Confirm integration tests, invalid-input handling, saved results, Git history and release packaging before declaring all seven phases complete.

## Project layout
- `src/`: C++ engines, maze generation and batch processing.
- `gui/app.py`, `gui/index.html`: Flask server and browser interface.
- `tests/test_correctness.cpp`: correctness checks.
- `scripts/benchmark_extended.py`: repeated benchmarks.
- `scripts/docs/SRS.md`: software requirements and design.

## Requirements source
Semester Projects and Presentations, 26 November 2026, pp. 1–2 and 12–13 (Project 38).
