#include "common.hpp"
#include <queue>
#include <limits>
#include <cmath>
#include <algorithm>

using namespace std;

// Helper: reconstruct path from parent array
static void build_path(const vector<int>& parent, int start_idx, int goal_idx,
                       vector<int>& out_path) {
    int cur = goal_idx;
    while (cur != -1) {
        out_path.push_back(cur);
        if (cur == start_idx) break;
        cur = parent[cur];
    }
    reverse(out_path.begin(), out_path.end());
}

// 1. BFS Serial (returns path + visited order)
Result bfs_serial(const Maze& m, int sr, int sc, int gr, int gc,
                  vector<int>* out_path,
                  vector<int>* out_visited_order) {

    Result res;
    if (out_path) out_path->clear();
    if (out_visited_order) out_visited_order->clear();
    if (!m.open(sr, sc) || !m.open(gr, gc)) return res;
    int R = m.R, C = m.C;
    vector<int> dist(R * C, -1);
    vector<int> parent;
    if (out_path) parent.assign(R * C, -1);
    queue<int> q;

    dist[sr * C + sc] = 0;
    q.push(sr * C + sc);

    int dr[4] = {-1, 1, 0, 0};
    int dc[4] = {0, 0, -1, 1};
    long long visited = 0;

    while (!q.empty()) {
        int idx = q.front();
        q.pop();
        visited++;
        if (out_visited_order) out_visited_order->push_back(idx);

        int r = idx / C;
        int c = idx % C;

        if (r == gr && c == gc) {
            res.dist = dist[idx];
            break;
        }

        for (int k = 0; k < 4; k++) {
            int nr = r + dr[k];
            int nc = c + dc[k];
            if (!m.open(nr, nc)) continue;

            int nidx = nr * C + nc;
            if (dist[nidx] != -1) continue;

            dist[nidx] = dist[idx] + 1;
            if (out_path) parent[nidx] = idx;
            q.push(nidx);
        }
    }

    res.cells_visited = visited;
    if (out_path && res.dist != -1) build_path(parent, sr * C + sc, gr * C + gc, *out_path);
    return res;
}

// 2. Dijkstra Serial
Result dijkstra_serial(const Maze& m, int sr, int sc, int gr, int gc,
                       vector<int>* out_path = nullptr,
                       vector<int>* out_visited_order = nullptr) {
    Result res;
    if (out_path) out_path->clear();
    if (out_visited_order) out_visited_order->clear();
    if (!m.open(sr, sc) || !m.open(gr, gc)) return res;
    int R = m.R, C = m.C;
    vector<int> dist(R * C, numeric_limits<int>::max());
    vector<int> parent(R * C, -1);
    using P = pair<int, int>;
    priority_queue<P, vector<P>, greater<P>> pq;

    dist[sr * C + sc] = 0;
    pq.push({0, sr * C + sc});

    int dr[4] = {-1, 1, 0, 0};
    int dc[4] = {0, 0, -1, 1};
    long long visited = 0;

    while (!pq.empty()) {
        auto [d, idx] = pq.top();
        pq.pop();
        visited++;
        if (out_visited_order) out_visited_order->push_back(idx);

        if (d != dist[idx]) continue;

        int r = idx / C;
        int c = idx % C;

        if (r == gr && c == gc) {
            res.dist = d;
            break;
        }

        for (int k = 0; k < 4; k++) {
            int nr = r + dr[k];
            int nc = c + dc[k];
            if (!m.open(nr, nc)) continue;

            int nidx = nr * C + nc;
            if (d + 1 < dist[nidx]) {
                dist[nidx] = d + 1;
                parent[nidx] = idx;
                pq.push({d + 1, nidx});
            }
        }
    }

    res.cells_visited = visited;
    if (out_path && res.dist != -1) build_path(parent, sr * C + sc, gr * C + gc, *out_path);
    return res;
}

// 3. A* Serial
Result astar_serial(const Maze& m, int sr, int sc, int gr, int gc,
                    vector<int>* out_path = nullptr,
                    vector<int>* out_visited_order = nullptr) {
    Result res;
    if (out_path) out_path->clear();
    if (out_visited_order) out_visited_order->clear();
    if (!m.open(sr, sc) || !m.open(gr, gc)) return res;
    int R = m.R, C = m.C;
    vector<int> gscore(R * C, numeric_limits<int>::max());
    vector<int> parent(R * C, -1);
    using P = pair<int, int>;
    priority_queue<P, vector<P>, greater<P>> pq;

    auto h = [&](int r, int c) { return abs(r - gr) + abs(c - gc); };

    gscore[sr * C + sc] = 0;
    pq.push({h(sr, sc), sr * C + sc});

    int dr[4] = {-1, 1, 0, 0};
    int dc[4] = {0, 0, -1, 1};
    long long visited = 0;

    while (!pq.empty()) {
        auto [f, idx] = pq.top();
        pq.pop();
        visited++;
        if (out_visited_order) out_visited_order->push_back(idx);

        int r = idx / C;
        int c = idx % C;

        if (r == gr && c == gc) {
            res.dist = gscore[idx];
            break;
        }

        for (int k = 0; k < 4; k++) {
            int nr = r + dr[k];
            int nc = c + dc[k];
            if (!m.open(nr, nc)) continue;

            int nidx = nr * C + nc;
            int ng = gscore[idx] + 1;

            if (ng < gscore[nidx]) {
                gscore[nidx] = ng;
                parent[nidx] = idx;
                pq.push({ng + h(nr, nc), nidx});
            }
        }
    }

    res.cells_visited = visited;
    if (out_path && res.dist != -1) build_path(parent, sr * C + sc, gr * C + gc, *out_path);
    return res;
}