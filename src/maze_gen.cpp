#include "common.hpp"
#include <random>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace std;

Maze generate_maze(int R, int C, double wall_prob = 0.25, unsigned seed = 42) {
    if (R < 1 || C < 1 || R > 10000 || C > 10000) throw std::invalid_argument("Maze dimensions must be 1..10000");
    Maze m;
    m.R = R;
    m.C = C;
    m.grid.assign(R * C, 1);

    mt19937 rng(seed);
    uniform_real_distribution<double> u(0.0, 1.0);

    for (int r = 0; r < R; r++) {
        for (int c = 0; c < C; c++) {
            if (u(rng) < wall_prob) {
                m.grid[r * C + c] = 0;
            }
        }
    }

    // Start (0,0) aur Goal (R-1,C-1) aur unka rasta open rakhein
    m.grid[0] = 1;
    m.grid[C - 1] = 1; // (0, C-1)
    m.grid[(R - 1) * C] = 1; // (R-1, 0)
    m.grid[(R - 1) * C + (C - 1)] = 1; // (R-1, C-1)

    // Seedha rasta (L-shape) guarantee karein: (0,0) -> (R-1,0) -> (R-1,C-1)
    for (int r = 0; r < R; r++) m.grid[r * C + 0] = 1;
    for (int c = 0; c < C; c++) m.grid[(R - 1) * C + c] = 1;

    return m;
}

void save_maze(const Maze& m, const string& path) {
    ofstream f(path);
    f << m.R << " " << m.C << "\n";
    for (int r = 0; r < m.R; r++) {
        for (int c = 0; c < m.C; c++) {
            f << (m.grid[r * m.C + c] ? '1' : '0');
        }
        f << "\n";
    }
}

Maze load_maze(const string& path) {
    ifstream f(path);
    Maze m;
    if (!(f >> m.R >> m.C)) {
        cout << "Error: Maze file nahi mili: " << path << endl;
        return m;
    }
    if (m.R < 1 || m.C < 1 || m.R > 10000 || m.C > 10000) return Maze{};
    m.grid.assign(m.R * m.C, 0);
    string line;
    for (int r = 0; r < m.R; r++) {
        if (!(f >> line) || line.size() != size_t(m.C) || line.find_first_not_of("01") != string::npos) return Maze{};
        for (int c = 0; c < m.C; c++) {
            m.grid[r * m.C + c] = (line[c] == '1');
        }
    }
    return m;
}