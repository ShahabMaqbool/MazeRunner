#pragma once
#include <vector>
#include <cstdint>
#include <string>

using namespace std;

struct Maze {
    int R = 0, C = 0;
    vector<uint8_t> grid; // 1 = open, 0 = wall

    bool open(int r, int c) const {
        return r >= 0 && r < R && c >= 0 && c < C && grid[r * C + c];
    }
};

struct Query {
    int sr, sc, gr, gc;
};

struct Result {
    int dist = -1;
    long long cells_visited = 0;
};

Result bfs_serial(const Maze& m, int sr, int sc, int gr, int gc,
                  vector<int>* out_path = nullptr,
                  vector<int>* out_visited_order = nullptr);

Result bfs_omp(const Maze& m, int sr, int sc, int gr, int gc, int nthreads,
               vector<int>* out_path = nullptr,
               vector<int>* out_visited_order = nullptr);

Maze load_maze(const string& path);
Maze generate_maze(int rows, int cols, double wall_prob, unsigned int seed);