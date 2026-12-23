#include "common.hpp"
#include <iostream>
#include <chrono>
#include <string>
#include <fstream>

using namespace std;

Maze generate_maze(int R, int C, double wall_prob = 0.25, unsigned seed = 42);
void save_maze(const Maze& m, const string& path);
Maze load_maze(const string& path);

Result dijkstra_serial(const Maze& m, int sr, int sc, int gr, int gc,
                       vector<int>* out_path = nullptr,
                       vector<int>* out_visited_order = nullptr);
Result astar_serial(const Maze& m, int sr, int sc, int gr, int gc,
                    vector<int>* out_path = nullptr,
                    vector<int>* out_visited_order = nullptr);


static void write_trace(const string& trace_path,
                        const vector<int>& path,
                        const vector<int>& visited,
                        int C, int dist, long long visited_cnt) {
    ofstream tf(trace_path);
    tf << dist << " " << visited_cnt << " " << path.size() << "\n";
    tf << visited.size() << "\n";
    for (int idx : visited) tf << (idx / C) << " " << (idx % C) << "\n";
    for (int idx : path)    tf << (idx / C) << " " << (idx % C) << "\n";
}

int main(int argc, char** argv) {
    string cmd = (argc > 1) ? argv[1] : "help";

    if (cmd == "gen") {
        int R = 100, C = 100;
        if (argc >= 3) R = stoi(argv[2]);
        if (argc >= 4) C = stoi(argv[3]);
        string out = (argc >= 5) ? argv[4] : "mazes/maze.txt";
        Maze m = generate_maze(R, C);
        save_maze(m, out);
        cout << "Generated " << R << "x" << C << " -> " << out << endl;
    }
    else if (cmd == "run") {
        if (argc < 8) {
            cout << "Usage: run <maze> <bfs|dijkstra|astar|omp> sr sc gr gc [threads] [--trace file]\n";
            return 1;
        }
        Maze m = load_maze(argv[2]);
        if (m.R == 0) return 1;

        string algo = argv[3];
        int sr = stoi(argv[4]), sc = stoi(argv[5]);
        int gr = stoi(argv[6]), gc = stoi(argv[7]);

        int threads = 4;
        string trace_path = "";
        for (int i = 8; i < argc; i++) {
            string a = argv[i];
            if (a == "--trace" && i + 1 < argc) {
                trace_path = argv[++i];
            } else if (a[0] != '-') {
                threads = stoi(a);
            }
        }

        vector<int> path, visited_order;
        auto t0 = chrono::high_resolution_clock::now();
        Result r;
        if (algo == "bfs")
            r = bfs_serial(m, sr, sc, gr, gc, trace_path.empty()? nullptr : &path,
                           trace_path.empty()? nullptr : &visited_order);
        else if (algo == "dijkstra")
            r = dijkstra_serial(m, sr, sc, gr, gc, trace_path.empty()? nullptr : &path,
                                trace_path.empty()? nullptr : &visited_order);
        else if (algo == "astar")
            r = astar_serial(m, sr, sc, gr, gc, trace_path.empty()? nullptr : &path,
                             trace_path.empty()? nullptr : &visited_order);
        else if (algo == "omp")
            r = bfs_omp(m, sr, sc, gr, gc, threads, trace_path.empty()? nullptr : &path, trace_path.empty()? nullptr : &visited_order);
        else {
            cout << "Unknown algo: " << algo << endl;
            return 1;
        }
        auto t1 = chrono::high_resolution_clock::now();
        double ms = chrono::duration<double, milli>(t1 - t0).count();

        cout << "dist=" << r.dist
             << " visited=" << r.cells_visited
             << " time_ms=" << ms << endl;

        if (!trace_path.empty()) {
            write_trace(trace_path, path, visited_order, m.C, r.dist, r.cells_visited);
        }
    }
    else if (cmd == "compare") {
        if (argc < 7) {
            cout << "Usage: compare <maze> sr sc gr gc\n";
            return 1;
        }
        Maze m = load_maze(argv[2]);
        int sr = stoi(argv[3]), sc = stoi(argv[4]);
        int gr = stoi(argv[5]), gc = stoi(argv[6]);

        auto run_one = [&](const string& name, auto fn) {
            auto t0 = chrono::high_resolution_clock::now();
            Result r = fn();
            auto t1 = chrono::high_resolution_clock::now();
            double ms = chrono::duration<double, milli>(t1 - t0).count();
            cout << name << " dist=" << r.dist << " visited=" << r.cells_visited
                 << " time_ms=" << ms << endl;
        };

        run_one("bfs", [&]{ return bfs_serial(m, sr, sc, gr, gc); });
        run_one("dijkstra", [&]{ return dijkstra_serial(m, sr, sc, gr, gc); });
        run_one("astar", [&]{ return astar_serial(m, sr, sc, gr, gc); });
    }
    else {
        cout << "Commands:\n"
             << "  gen R C out\n"
             << "  run maze algo sr sc gr gc [threads] [--trace file]\n"
             << "  compare maze sr sc gr gc\n";
    }
    return 0;
}