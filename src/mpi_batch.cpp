#include "common.hpp"
#include <mpi.h>
#include <iostream>
#include <fstream>
#include <algorithm>

using namespace std;

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    string maze_path = (argc > 1) ? argv[1] : "mazes/100.txt";
    string query_path = (argc > 2) ? argv[2] : "mazes/queries.txt";

    // Lab 12: Broadcast Maze
    int R = 0, C = 0;
    vector<uint8_t> grid;

    if (rank == 0) {
        Maze m = load_maze(maze_path);
        R = m.R;
        C = m.C;
        grid = m.grid;
    }

    MPI_Bcast(&R, 1, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Bcast(&C, 1, MPI_INT, 0, MPI_COMM_WORLD);

    if (rank != 0) grid.resize(R * C);
    MPI_Bcast(grid.data(), R * C, MPI_UNSIGNED_CHAR, 0, MPI_COMM_WORLD);

    Maze maze;
    maze.R = R;
    maze.C = C;
    maze.grid = grid;

    // Lab 12: Scatter Queries
    vector<Query> all_q;
    if (rank == 0) {
        ifstream qf(query_path);
        int sr, sc, gr, gc;
        while (qf >> sr >> sc >> gr >> gc) {
            all_q.push_back({sr, sc, gr, gc});
        }
    }

    int total_q = (int)all_q.size();
    MPI_Bcast(&total_q, 1, MPI_INT, 0, MPI_COMM_WORLD);

    int base = total_q / size;
    int rem = total_q % size;

    vector<int> q_counts(size), q_displs(size);
    vector<int> int_counts(size), int_displs(size);
    for (int i = 0, off = 0; i < size; i++) {
        q_counts[i] = base + (i < rem ? 1 : 0);
        q_displs[i] = off;
        int_counts[i] = q_counts[i] * 4;
        int_displs[i] = off * 4;
        off += q_counts[i];
    }

    int my_count = q_counts[rank];
    vector<int> sendbuf;
    if (rank == 0) {
        sendbuf.resize(total_q * 4);
        for (int i = 0; i < total_q; i++) {
            sendbuf[4 * i + 0] = all_q[i].sr;
            sendbuf[4 * i + 1] = all_q[i].sc;
            sendbuf[4 * i + 2] = all_q[i].gr;
            sendbuf[4 * i + 3] = all_q[i].gc;
        }
    }

    vector<int> recvbuf(my_count * 4);
    MPI_Scatterv(rank == 0 ? sendbuf.data() : nullptr,
                 rank == 0 ? int_counts.data() : nullptr,
                 rank == 0 ? int_displs.data() : nullptr, MPI_INT,
                 recvbuf.data(), my_count * 4, MPI_INT, 0, MPI_COMM_WORLD);

    vector<Query> my_q(my_count);
    for (int i = 0; i < my_count; i++) {
        my_q[i] = {recvbuf[4 * i], recvbuf[4 * i + 1],
                   recvbuf[4 * i + 2], recvbuf[4 * i + 3]};
    }

    // Compute
    double t0 = MPI_Wtime();
    vector<int> my_dist(my_count, -1);
    long long my_visited = 0;

    for (int i = 0; i < my_count; i++) {
        Result r = bfs_serial(maze, my_q[i].sr, my_q[i].sc, my_q[i].gr, my_q[i].gc);
        my_dist[i] = r.dist;
        my_visited += r.cells_visited;
    }
    double t1 = MPI_Wtime();

    // Lab 12: Gatherv results
    vector<int> all_dist;
    if (rank == 0) all_dist.resize(total_q);

    MPI_Gatherv(my_dist.data(), my_count, MPI_INT,
                rank == 0 ? all_dist.data() : nullptr,
                q_counts.data(), q_displs.data(), MPI_INT, 0, MPI_COMM_WORLD);

    // Lab 13: Reduce total visited & MINLOC best
    long long total_visited = 0;
    MPI_Reduce(&my_visited, &total_visited, 1, MPI_LONG_LONG, MPI_SUM, 0, MPI_COMM_WORLD);

    struct { int val; int idx; } in, out;
    in.val = 1000000000;
    in.idx = rank;
    for (int d : my_dist) {
        if (d >= 0 && d < in.val) in.val = d;
    }
    MPI_Reduce(&in, &out, 1, MPI_2INT, MPI_MINLOC, 0, MPI_COMM_WORLD);

    double my_time = t1 - t0, max_time = 0;
    MPI_Reduce(&my_time, &max_time, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        cout << "Queries: " << total_q << " | Processes: " << size << endl;
        cout << "Total Visited: " << total_visited << endl;
        cout << "Best Dist: " << out.val << " (Rank " << out.idx << ")" << endl;
        cout << "Max Time: " << max_time << " s" << endl;
    }

    MPI_Finalize();
    return 0;
}