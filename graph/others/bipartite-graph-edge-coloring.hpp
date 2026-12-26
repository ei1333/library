#pragma once

#include <algorithm>
#include <array>
#include <numeric>
#include <utility>
#include <vector>

/**
 * @brief Bipartite Graph Edge Coloring(二部グラフの辺彩色)
 *
 * @see https://ei1333.hateblo.jp/entry/2020/08/25/015955
 * @see https://web.math.princeton.edu/~nalon/PDFS/lex2.pdf
 */
struct BipariteGraphEdgeColoring {
 private:
  std::vector<std::vector<int> > ans;
  std::vector<int> A, B;

  struct RegularGraph {
    int k{}, n{};
    std::vector<int> A, B;
  };
  RegularGraph g;

  static std::vector<int> compress(std::vector<int>& side, int& k) {
    std::vector<int> ord(side.size()), deg;
    std::iota(ord.begin(), ord.end(), 0);
    std::sort(ord.begin(), ord.end(),
              [&](int i, int j) { return side[i] < side[j]; });
    int last = -1;
    for (int i : ord) {
      if (deg.empty() || last != side[i]) {
        last = side[i];
        deg.emplace_back(0);
      }
      k = std::max(k, ++deg.back());
      side[i] = (int)deg.size() - 1;
    }
    return deg;
  }

  // Consecutive groups have combined degree greater than k.
  static int contract(std::vector<int>& side, std::vector<int>& deg, int k) {
    int n = 0, used = k;
    for (int& d : deg) {
      if (d > k - used) {
        ++n;
        used = 0;
      }
      used += d;
      d = n - 1;
    }
    for (int& v : side) v = deg[v];
    return n;
  }

  RegularGraph build_k_regular_graph() const {
    RegularGraph graph{0, 0, A, B};
    auto left = compress(graph.A, graph.k);
    auto right = compress(graph.B, graph.k);
    graph.n = std::max(contract(graph.A, left, graph.k),
                       contract(graph.B, right, graph.k));
    // Pair the missing incidences on the two sides in order.
    for (auto side : {&graph.A, &graph.B}) {
      std::vector<int> missing(graph.n, graph.k);
      for (int v : *side) --missing[v];
      for (int v = 0; v < graph.n; ++v) {
        side->insert(side->end(), missing[v], v);
      }
    }
    return graph;
  }

  // Pair incident edges at each vertex. Following the pairs alternately
  // on the left and right partitions the edges into even circuits.
  std::array<std::vector<int>, 2> split(const std::vector<int>& ord) const {
    int m = (int)g.A.size();
    std::vector<int> pending(2 * g.n, -1);
    std::vector<std::array<int, 2> > mate(ord.size());
    auto pair_edge = [&](int i, int v, int side) {
      int& j = pending[v];
      if (j == -1) {
        j = i;
      } else {
        mate[i][side] = j;
        mate[j][side] = i;
        j = -1;
      }
    };
    for (int i = 0; i < (int)ord.size(); ++i) {
      int e = ord[i];
      pair_edge(i, e < m ? g.A[e] : e - m, 0);
      pair_edge(i, g.n + (e < m ? g.B[e] : e - m), 1);
    }
    std::array<std::vector<int>, 2> parts;
    for (auto& p : parts) p.reserve(ord.size() / 2);
    std::vector<bool> used(ord.size());
    for (int i = 0; i < (int)ord.size(); ++i) {
      int e = i, side = 0;
      while (!used[e]) {
        used[e] = true;
        parts[side].emplace_back(ord[e]);
        e = mate[e][side];
        side ^= 1;
      }
    }
    return parts;
  }

  // Alon's reduction: pad to a power of two with copies of a temporary
  // matching (edges m + i join the two copies of vertex i).
  std::vector<int> remove_matching(const std::vector<int>& ord, int k) {
    int m = (int)g.A.size();
    long long d = 1;
    while (d < (long long)ord.size()) d *= 2;
    std::vector<long long> weight(m + g.n);
    for (int e : ord) weight[e] = d / k;
    for (int i = 0; i < g.n; ++i) weight[m + i] = d % k;

    // There are fewer than d temporary copies. Keep at most half of
    // them at each split, so none remain when the degree reaches one.
    for (; d > 1; d /= 2) {
      std::vector<int> odd;
      odd.reserve(ord.size() + g.n);
      auto halve = [&](int e) {
        if (weight[e] & 1) odd.emplace_back(e);
        weight[e] /= 2;
      };
      for (int e : ord) halve(e);
      for (int i = 0; i < g.n; ++i) halve(m + i);
      if (odd.empty()) continue;
      auto parts = split(odd);
      int balance = 0;
      for (int e : parts[0]) balance += e >= m;
      for (int e : parts[1]) balance -= e >= m;
      for (int e : parts[balance > 0]) ++weight[e];
    }
    ans.emplace_back();
    ans.back().reserve(g.n);
    std::vector<int> rest;
    rest.reserve(ord.size() - g.n);
    for (int e : ord) {
      if (weight[e]) {
        ans.back().emplace_back(e);
      } else {
        rest.emplace_back(e);
      }
    }
    return rest;
  }

  void rec(const std::vector<int>& ord, int k) {
    if (k == 1) {
      ans.emplace_back(ord);
    } else if (k & 1) {
      rec(remove_matching(ord, k), k - 1);
    } else {
      auto parts = split(ord);
      rec(parts[0], k / 2);
      // Move whole color classes to make the second degree a power of
      // two. Only the first recursive branch can need a matching.
      int r = k / 2;
      while (r & (r - 1)) {
        parts[1].insert(parts[1].end(), ans.back().begin(), ans.back().end());
        ans.pop_back();
        ++r;
      }
      rec(parts[1], r);
    }
  }

 public:
  explicit BipariteGraphEdgeColoring() = default;

  void add_edge(int a, int b) {
    A.emplace_back(a);
    B.emplace_back(b);
  }

  std::vector<std::vector<int> > build() {
    if (A.empty()) return {};
    g = build_k_regular_graph();
    std::vector<int> ord(g.A.size());
    std::iota(ord.begin(), ord.end(), 0);
    ans.clear();
    ans.reserve(g.k);
    rec(ord, g.k);
    for (auto& color : ans) {
      color.erase(std::remove_if(color.begin(), color.end(),
                                 [&](int e) { return e >= (int)A.size(); }),
                  color.end());
    }
    return std::move(ans);
  }
};
