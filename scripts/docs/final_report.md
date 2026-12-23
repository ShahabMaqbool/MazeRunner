# MazeRunner — Final Project Report

**Course:** Parallel and Distributed Computing (CSDC-44-L)  
**Project:** 38 — MazeRunner: Pathfinding Engine for Maps and Games  
**Group:** 18 (Class 2)  
**Members:** Shahab Maqbool (ITF11244), Agha Saad Bashir (ITS11197)

---

## 1. Introduction
MazeRunner is a high-performance pathfinding application for maps and games. It generates large mazes (tested up to 500×500 in GUI and scalable to 10,000×10,000 via CLI), allows users to load map images, set start and goal points, compare BFS, Dijkstra, and A* side-by-side, and watch the search spread via animation.

The system includes a **serial engine**, an **OpenMP shared-memory parallel engine** (frontier-level BFS and multi-query batch), and an **MPI distributed-memory batch engine** using collectives (`MPI_Bcast`, `MPI_Scatterv`, `MPI_Gatherv`, `MPI_Reduce`, `MPI_MINLOC`).

---

## 2. Design and Implementation

### 2.1 Data Structures (`src/common.hpp`)
- `Maze`: rows `R`, cols `C`, flat `vector<uint8_t> grid` (1 = open, 0 = wall).
- `Query`: start `(sr, sc)` and goal `(gr, gc)`.
- `Result`: shortest distance and total cells visited.

### 2.2 Modules
- `src/maze_gen.cpp`: random maze generator with guaranteed L-shaped open path and start/goal open.
- `src/serial.cpp`: serial BFS, Dijkstra, A* with optional path reconstruction and visited-order trace export.
- `src/bfs_omp.cpp`: OpenMP frontier-parallel BFS using `#pragma omp for schedule(dynamic, 64)`, per-thread private frontiers, atomic CAS for race-free visited marking, and `#pragma omp single` for visited count.
- `src/batch_omp.cpp`: OpenMP multi-query batch (`#pragma omp parallel for reduction(+:total_visited) schedule(dynamic)`) distributing 200 independent queries across threads.
- `src/mpi_batch.cpp`: MPI batch mode with `MPI_Bcast` (maze), `MPI_Scatterv` (queries), `MPI_Gatherv` (results), `MPI_Reduce(MPI_SUM)` (total visited), `MPI_Reduce(MPI_MINLOC)` (best path & rank), and `MPI_Wtime`/`MPI_MAX`.
- `gui/app.py`: Tkinter GUI with canvas, zoom, start/goal click, search-spread animation, animation speed slider, algorithm picker, compare dialog, image loading, and statistics panel.

---

## 3. Testing
- `tests/test_correctness.cpp` verified serial vs OpenMP BFS on 20 random 50×50 mazes and 1×1 edge case.
- **Result:** `ALL TESTS PASSED!`
- Edge cases: unreachable goal (`dist = -1`), start == goal (`dist = 0`), all walls, all open.

---

## 4. Performance Evaluation

### 4.1 OpenMP Batch (`batch_omp.exe`, 500×500, 200 queries)
| Threads | Time (s) | Speedup (T1/Tp) | Efficiency (S/p) |
|---|---|---|---|
| 1 | 1.202 | 1.00 | 100.0% |
| 2 | 0.903 | 1.33 | 66.6% |
| 4 | 0.620 | 1.94 | 48.5% |
| 8 | 0.493 | 2.44 | 30.5% |

*Total cells visited (constant across all runs): 2,884,475.*

### 4.2 MPI Batch (`mpi_batch.exe`, 500×500, 200 queries)
| Processes | Max Time (s) | Speedup (T1/Tp) | Best Dist | Best Rank |
|---|---|---|---|---|
| 1 | 0.328212 | 1.00 | 0 | 0 |
| 2 | 0.206630 | 1.59 | 0 | 0 |
| 4 | 0.154451 | 2.13 | 0 | 0 |
| 8 | 0.067435 | 4.87 | 0 | 0 |

### 4.3 Bottleneck Analysis
- **Frontier imbalance:** Early and late BFS levels have small frontiers, limiting thread utilization.
- **Atomic CAS contention:** Multiple threads marking neighboring open cells cause minor contention on shared `dist`.
- **Serial frontier merge:** Merging local frontiers after each level adds overhead.
- **Memory bandwidth:** 500×500 grid = 250k cells; larger grids (10,000×10,000) require ~100 MB visited array, making memory bandwidth the limiting factor.
- **MPI collective overhead:** `Bcast` of the full maze scales with grid size; batch queries amortize this cost well (4.87× speedup at 8 processes).

---

## 5. Conclusion
MazeRunner successfully demonstrates serial, OpenMP, and MPI parallel pathfinding. All correctness tests passed, GUI fulfills every project requirement (generate/load map, set start/goal, compare BFS/Dijkstra/A*, watch spread, zoom, stats panel), and performance evaluation confirms scalable speedup in both shared-memory and distributed-memory modes. All seven development phases are complete.

---

## 6. References
- Rauber & Rünger, *Parallel Programming for Multicore and Cluster Systems* (2010), Ch. 3–4.
- Coulouris et al., *Distributed Systems: Concepts and Design* (5th ed., 2012).
- Course Lab Manuals 2–8, 10–13 (OpenMP and MPI).