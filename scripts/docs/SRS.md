# Software Requirements Specification — MazeRunner

**Course:** Parallel and Distributed Computing (CSDC-44-L)  
**Project:** 38 | Class 2 | Group 18  
**Members:** Shahab Maqbool (ITF11244), Agha Saad Bashir (ITS11197)  
**Version:** 1.0 — 23 December 2026

## 1. Purpose and scope
MazeRunner is an educational pathfinding application for maps and games. It demonstrates serial search, shared-memory parallel search and distributed batch processing through a browser interface. The requirements follow the instructor's Semester Projects and Presentations, pp. 1–2 and 12–13.

## 2. Users and user stories
- As a student, I want to generate a maze or upload a map so I can experiment with pathfinding.
- As a user, I want to select start and goal cells and edit obstacles so I can define a search problem.
- As a learner, I want to compare BFS, Dijkstra and A* and watch their search spread.
- As a developer, I want to configure OpenMP threads and run MPI batches so I can study parallel performance.
- As an evaluator, I want to see timing, visited cells, path length, speedup, efficiency and memory measurements.

## 3. Functional requirements
| ID | Requirement | Evidence/status |
|---|---|---|
| FR-01 | Generate grids up to 10,000 × 10,000 cells. | Demonstrated in CLI and web UI. |
| FR-02 | Import PNG/JPG maps into a grid. | Demonstrated in web UI. |
| FR-03 | Select start/goal, draw or erase walls and clear walls. | Normal-grid controls present; large-mode editing limited. |
| FR-04 | Compute shortest paths with BFS, Dijkstra and A* using Manhattan heuristic. | Algorithms documented; full regression verification pending. |
| FR-05 | Compare BFS, Dijkstra and A* on identical input. | Compare control present; full comparison verification pending. |
| FR-06 | Animate visited cells and display shortest path, with zoom and speed controls. | Demonstrated on 101 × 101; full large-grid overlay unavailable. |
| FR-07 | Display visited cells, execution time and path length. | Demonstrated. |
| FR-08 | Process BFS frontiers using OpenMP with configurable thread count and race-free visited marking. | Parallel results and correctness-test pass reported. |
| FR-09 | Distribute thousands of independent queries across MPI processes and aggregate results. | 2,000-query, four-process batch demonstrated. |
| FR-10 | Support OpenMP independent-query batch execution. | Documented CLI module; current build not independently verified. |
| FR-11 | Clear search results without removing maze walls. | Demonstrated. |
| FR-12 | Save performance results and report invalid inputs or unreachable goals clearly. | Benchmark CSV output implemented; UI result saving and comprehensive invalid-input tests require verification. |

## 4. Use cases
| Use case | Preconditions | Main flow | Expected result / alternative |
|---|---|---|---|
| UC-01 Generate/load map | Application running | Choose size and generate, or upload image | Grid appears; invalid input should produce an error. |
| UC-02 Find path | Valid grid and endpoints | Select algorithm, threads if relevant, Run Search | Show statistics and supported visualization; report unreachable goal when applicable. |
| UC-03 Compare algorithms | Same grid and endpoints | Click Compare All 3 | Present comparable BFS, Dijkstra and A* results. |
| UC-04 Run MPI batch | MPI runtime and executable available | Click MPI Batch | Return aggregated query statistics; report process failure clearly. |
| UC-05 Benchmark | Engine built | Execute benchmark script with size and repeats | Save CSV metrics and optional graphs. |

## 5. Architecture and communication
```mermaid
flowchart TD
    U[Browser UI: canvas and controls] <-->|HTTP requests and responses| F[Python Flask server]
    F <-->|Subprocess arguments and results| C[C++ serial and OpenMP engine]
    F <-->|MPI launcher and results| M[MPI batch engine]
    C --> S[Serial BFS / Dijkstra / A*]
    C --> O[OpenMP frontier BFS]
    M --> P[MPI worker processes]
    C <--> D[(Maze and trace files)]
    M <--> D
    B[Benchmark script] --> C
    B --> R[(CSV results and optional graphs)]
```

The browser presents the map and settings; Flask validates and forwards requests to the engine. C++ handles computational work. OpenMP shares the grid and divides each BFS frontier across threads; visited marking must prevent duplicate discovery and frontier merging must preserve level order. MPI broadcasts the maze, distributes independent queries, gathers results and reduces aggregate statistics. The documented collectives include Bcast, Scatterv, Gatherv, Reduce and MINLOC. Maze/query/trace files and benchmark CSVs provide file-based storage; no database is required by the current design.

## 6. UI mockup (schematic of current interface)
```text
+------------------------------------------------------------------+
| MazeRunner | Run Search | Compare All 3 | MPI Batch | Clear | Gen |
+----------------------+-------------------------------------------+
| Algorithm picker     |                                           |
| Grid size / Threads  |                 Map canvas                |
| Zoom / Speed         |        Green start / Red goal             |
| Load map image       |        Blue visited / Yellow path         |
| Draw / Erase         |                                           |
| Set Start / Goal     |                                           |
| Clear All Walls      |                                           |
| Visited / Time / Len |                                           |
| Status message       |                                           |
+----------------------+-------------------------------------------+
```

## 7. Non-functional requirements
- **Technology:** C++17, OpenMP, Microsoft MPI, Python Flask and browser UI.
- **Correctness:** Parallel BFS distance must equal serial BFS for identical input. For unit-cost movement, BFS, Dijkstra and admissible A* must agree on shortest distance.
- **Concurrency:** Shared visited state and frontier construction must be race-free.
- **Scalability:** Support a 100-million-cell generated grid and batch processing of thousands of queries; avoid materializing full visualization traces in large mode.
- **Performance evaluation:** Measure time, speedup and efficiency for 1, 2, 4 and 8 threads/processes across at least three sizes. Explain bottlenecks; speedup is a measured outcome, not a guarantee.
- **Usability:** Provide readable controls, statistics, status messages and adjustable visualization.
- **Reliability:** Handle invalid files, out-of-range endpoints, blocked endpoints, unreachable paths and engine failures without crashing.
- **Maintainability:** Separate UI, serial engine, parallel modules and tests; maintain Git history and installation instructions.

## 8. Acceptance and verification plan
| Test | Acceptance criterion | Current evidence |
|---|---|---|
| Correctness | Serial and OpenMP distances agree | Supplied test executable reports ALL TESTS PASSED. |
| Large grid | 10,000 × 10,000 search completes | Demonstrated; 19,998 edges / 19,999 path cells. |
| Image import and animation | Imported map displays and supported search animates | Demonstrated on normal grid. |
| MPI batch | Thousands of queries complete across processes | 2,000 queries / four processes demonstrated. |
| Repeated benchmarks | Three sizes, 1/2/4/8 configurations, graphs and analysis | Latest evidence: two sizes, 1/2/4 threads, five repetitions, memory measured. Remaining coverage pending. |
| Edge cases and integration | Invalid inputs, unreachable paths and UI/engine errors handled | Full test report pending verification. |
| Release | Install guide, user manual, Git-controlled release and 10–15 page report | Completion not independently verified. |

## 9. Known limitations
Large mode currently provides compact visualization and numerical results without full search animation, path overlay or manual editing. Full-scale GUI feature parity is not claimed. Latest repeated benchmarks show OpenMP BFS can be slower than serial BFS; frontier synchronization and memory traffic are potential bottlenecks. Peak engine memory does not represent total application memory.

## 10. Reference
Instructor: Semester Projects and Presentations, 26 November 2026, pp. 1–2 (development phases), p. 5 (group allocation), pp. 12–13 (MazeRunner requirements).
