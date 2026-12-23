#include "common.hpp"
#include <omp.h>
#include <atomic>
#include <memory>
#include <algorithm>

Result bfs_omp(const Maze& m, int sr, int sc, int gr, int gc,
               int nthreads, vector<int>* out_path, vector<int>* out_visited_order) {
    Result result;
    if (out_path) out_path->clear();
    if (out_visited_order) out_visited_order->clear();
    if (!m.open(sr, sc) || !m.open(gr, gc) || nthreads < 1) return result;
    const int start = sr*m.C+sc, goal = gr*m.C+gc;
    const int n = m.R*m.C;
    auto parent = std::make_unique<std::atomic<int>[]>(n);
    #pragma omp parallel for num_threads(nthreads) schedule(static)
    for (int i=0; i<n; ++i) parent[i].store(-1, std::memory_order_relaxed);
    parent[start].store(start);
    vector<int> frontier{start};
    vector<vector<int>> local(nthreads);
    int depth=0;
    bool done=false;
    #pragma omp parallel num_threads(nthreads) shared(frontier, local, depth, done, result)
    {
        int tid=omp_get_thread_num();
        while (true) {
            #pragma omp single
            {
                done=frontier.empty();
                if (!done) {
                    result.cells_visited += frontier.size();
                    if (out_visited_order) out_visited_order->insert(out_visited_order->end(), frontier.begin(), frontier.end());
                    if (parent[goal].load()!=-1) { result.dist=depth; done=true; }
                }
            }
            if (done) break;
            #pragma omp for schedule(static)
            for (int i=0; i<(int)frontier.size(); ++i) {
                int idx=frontier[i], r=idx/m.C, c=idx%m.C;
                const int dr[]={-1,1,0,0}, dc[]={0,0,-1,1};
                for (int k=0;k<4;++k) {
                    int nr=r+dr[k], nc=c+dc[k];
                    if (!m.open(nr,nc)) continue;
                    int next=nr*m.C+nc, expected=-1;
                    if (parent[next].load(std::memory_order_relaxed) == -1 &&
                        parent[next].compare_exchange_strong(expected,idx, std::memory_order_relaxed)) local[tid].push_back(next);
                }
            }
            #pragma omp single
            {
                frontier.swap(local[0]);
                local[0].clear();
                for (size_t t=1; t<local.size(); ++t) {
                    auto& v=local[t];
                    frontier.insert(frontier.end(),v.begin(),v.end());
                    v.clear();
                }
                ++depth;
            }
        }
    }
    if (out_path && result.dist>=0) {
        for (int p=goal;;p=parent[p].load()) { out_path->push_back(p); if(p==start) break; }
        std::reverse(out_path->begin(),out_path->end());
    }
    return result;
}
