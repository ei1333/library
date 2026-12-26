// competitive-verifier: STANDALONE

#include "../../graph/others/bipartite-graph-edge-coloring.hpp"

#include <algorithm>
#include <cassert>
#include <map>
#include <random>
#include <set>
#include <utility>
#include <vector>

using Edge = std::pair<int, int>;

void check(const std::vector<Edge>& edges) {
  BipariteGraphEdgeColoring graph;
  std::map<int, int> left, right;
  int degree = 0;
  for (auto [u, v] : edges) {
    graph.add_edge(u, v);
    degree = std::max({degree, ++left[u], ++right[v]});
  }

  for (int t = 0; t < 2; ++t) {
    auto colors = graph.build();
    assert((int)colors.size() == degree);
    std::vector<int> seen(edges.size());
    for (const auto& color : colors) {
      std::set<int> a, b;
      for (int e : color) {
        assert(0 <= e && e < (int)edges.size());
        ++seen[e];
        a.insert(edges[e].first);
        b.insert(edges[e].second);
      }
      assert(a.size() == color.size() && b.size() == color.size());
    }
    for (int count : seen) assert(count == 1);
  }
}

int main() {
  check({});
  check({{0, 1000000000}, {1, 1000000000}, {0, 2}});
  check({{0, 1}, {0, 1}, {0, 1}, {1, 0}, {1, 2}, {2, 2}});
  for (int d : {1, 2, 3, 6, 7, 8, 13, 31}) {
    std::vector<Edge> edges;
    for (int u = 0; u < 13; ++u) {
      for (int i = 0; i < d; ++i) edges.emplace_back(u, (u + i) % 13);
    }
    check(edges);
  }

  std::mt19937 rng(123456789);
  for (int t = 0; t < 500; ++t) {
    int l = 1 + rng() % 20, r = 1 + rng() % 20;
    std::vector<Edge> edges(rng() % 100);
    for (auto& [u, v] : edges) {
      u = rng() % l;
      v = rng() % r;
    }
    check(edges);
  }
}
