#include "../src/common.hpp"
#include <omp.h>
#include <iostream>
#include <cassert>

using namespace std;

Maze generate_maze(int R, int C, double wall_prob, unsigned seed);

int main() {
    cout << "Testing correctness..." << endl;

    for (int seed = 1; seed <= 20; seed++) {
        Maze m = generate_maze(50, 50, 0.25, seed);
        Result r_ser = bfs_serial(m, 0, 0, 49, 49);
        for (int threads : {1,2,4,8}) {
        vector<int> path;
        Result r_omp = bfs_omp(m, 0, 0, 49, 49, threads, &path);
        assert(path.size() == size_t(r_omp.dist+1));
        for (size_t i=1;i<path.size();++i) { assert(m.open(path[i]/m.C,path[i]%m.C)); assert(abs(path[i]/m.C-path[i-1]/m.C)+abs(path[i]%m.C-path[i-1]%m.C)==1); }

        if (r_ser.dist != r_omp.dist) {
            cout << "FAIL seed " << seed << ": serial=" << r_ser.dist
                 << " omp=" << r_omp.dist << endl;
            return 1;
        }
    }

    }
    // Edge case: 1x1 maze
    Maze m1 = generate_maze(1, 1, 0.0, 1);
    Result r1 = bfs_serial(m1, 0, 0, 0, 0);
    assert(r1.dist == 0);

    assert(bfs_omp(m1,0,0,0,0,4).dist==0);
    assert(bfs_omp(m1,-1,0,0,0,4).dist==-1);
    Maze blocked{1,3,{1,0,1}};
    assert(bfs_omp(blocked,0,0,0,2,4).dist==-1);
    cout << "ALL TESTS PASSED!" << endl;
    return 0;
}