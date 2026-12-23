#include "common.hpp"
#include <omp.h>
#include <iostream>
#include <fstream>
#include <algorithm>

using namespace std;

Maze load_maze(const string& path);


int main(int argc, char** argv) {
    string maze_path = (argc > 1) ? argv[1] : "mazes/100.txt";
    string query_path = (argc > 2) ? argv[2] : "mazes/queries.txt";
    int nthreads = (argc > 3) ? stoi(argv[3]) : 4;

    Maze m = load_maze(maze_path);
    if (m.R == 0) return 1;

    vector<Query> queries;
    ifstream qf(query_path);
    Query q;
    while (qf >> q.sr >> q.sc >> q.gr >> q.gc) {
        queries.push_back(q);
    }

    if (queries.empty()) {
        cout << "Koi query nahi mili." << endl;
        return 1;
    }

    cout << "Running " << queries.size() << " queries on " << nthreads << " threads..." << endl;

    omp_set_num_threads(nthreads);
    double t0 = omp_get_wtime();
    vector<int> results(queries.size());
    long long total_visited = 0;

    #pragma omp parallel for reduction(+:total_visited) schedule(dynamic)
    for (int i = 0; i < (int)queries.size(); i++) {
        Result r = bfs_serial(m, queries[i].sr, queries[i].sc,
                              queries[i].gr, queries[i].gc);
        results[i] = r.dist;
        total_visited += r.cells_visited;
    }
    double t1 = omp_get_wtime();

    cout << "Time: " << (t1 - t0) << " s" << endl;
    cout << "Total Visited: " << total_visited << endl;
    for (int i = 0; i < min(5, (int)queries.size()); i++) {
        cout << "Query " << i << " dist = " << results[i] << endl;
    }
    return 0;
}
