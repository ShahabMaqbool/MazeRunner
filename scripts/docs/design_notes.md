# Design Notes — Parallel Engine
## OpenMP Frontier-Parallel BFS (`bfs_omp.cpp`)
- Level-by-level BFS: frontier split with `#pragma omp for schedule(dynamic, 64)`.
- Each thread builds a private local_next vector (`local_next[tid]`).
- Shared dist array updated race-free with `__atomic_compare_exchange_n` (CAS).
- `#pragma omp single` adds frontier size to total_visited once per level.
- Bottleneck: small frontiers in first/last BFS levels and CAS contention.
## OpenMP Batch (`batch_omp.cpp`)
- 200 independent queries distributed via `#pragma omp parallel for reduction(+:total_visited) schedule(dynamic)`.
- Each thread runs serial BFS for one query; avoids nested parallelism overhead.
## MPI Batch (`mpi_batch.cpp`)
- Rank 0 loads maze, then `MPI_Bcast` broadcasts R, C, grid to all ranks.
- Queries split with `MPI_Scatterv` (handles uneven counts).
- Results collected with `MPI_Gatherv`.
- `MPI_Reduce(MPI_SUM)` for total visited; `MPI_Reduce(MPI_MINLOC)` for best distance and rank; `MPI_Wtime` reduced with `MPI_MAX`.