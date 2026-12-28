#include "second_mst.hpp"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <queue>
#include <unordered_set>
#include <vector>

namespace mstlab {

SecondMSTResult SecondMSTSolver::solve(
    const Graph& graph, const MSTResult& mst, bool strict) const {
    SecondMSTResult result;
    result.strict = strict;
    const int n = graph.vertexCount();

    if (!mst.connected || n == 0 ||
        static_cast<int>(mst.edgeIds.size()) != n - 1) {
        return result;
    }

    struct TreeEdge {
        int to = -1;
        int edgeId = -1;
        long long weight = 0;
    };

    std::vector<std::vector<TreeEdge>> tree(static_cast<std::size_t>(n));
    std::unordered_set<int> treeEdgeIds;

    for (int edgeId : mst.edgeIds) {
        if (treeEdgeIds.find(edgeId) != treeEdgeIds.end()) {
            return result;
        }
        const std::optional<Graph::Edge> edge = graph.findEdge(edgeId);
        if (!edge.has_value()) {
            return result;
        }
        treeEdgeIds.insert(edgeId);
        tree[edge->u].push_back(TreeEdge{edge->v, edgeId, edge->weight});
        tree[edge->v].push_back(TreeEdge{edge->u, edgeId, edge->weight});
    }

    if (n > 1) {
        std::vector<int> seen(static_cast<std::size_t>(n), 0);
        std::vector<int> stack;
        stack.push_back(0);
        seen[0] = 1;
        while (!stack.empty()) {
            const int u = stack.back();
            stack.pop_back();
            for (const TreeEdge& edge : tree[u]) {
                if (!seen[edge.to]) {
                    seen[edge.to] = 1;
                    stack.push_back(edge.to);
                }
            }
        }
        for (int value : seen) {
            if (!value) {
                return result;
            }
        }
    }

    // 把所有非树边按一个端点分组。每一轮以 s 为根遍历树，
    // 得到 s 到所有顶点的路径最大边和严格次大边；
    // 然后只处理挂在 s 上的非树边。总复杂度 O(V^2 + E)。
    std::vector<std::vector<const Graph::Edge*>> extraAtVertex(
        static_cast<std::size_t>(n));
    for (const Graph::Edge& edge : graph.edges()) {
        if (treeEdgeIds.find(edge.id) == treeEdgeIds.end()) {
            extraAtVertex[static_cast<std::size_t>(edge.u)].push_back(&edge);
        }
    }

    constexpr long long NEG_INF =
        std::numeric_limits<long long>::min() / 4;
    int bestAddedEdge = -1;
    int bestRemovedEdge = -1;
    long long bestWeight = std::numeric_limits<long long>::max();

    for (int root = 0; root < n; ++root) {
        if (extraAtVertex[static_cast<std::size_t>(root)].empty()) {
            continue;
        }

        std::vector<long long> max1(static_cast<std::size_t>(n), NEG_INF);
        std::vector<long long> max2(static_cast<std::size_t>(n), NEG_INF);
        std::vector<int> max1Edge(static_cast<std::size_t>(n), -1);
        std::vector<int> max2Edge(static_cast<std::size_t>(n), -1);
        std::vector<int> parent(static_cast<std::size_t>(n), -1);

        std::vector<int> stack;
        stack.push_back(root);
        parent[root] = root;
        while (!stack.empty()) {
            const int u = stack.back();
            stack.pop_back();

            for (const TreeEdge& edge : tree[u]) {
                if (parent[edge.to] != -1) {
                    continue;
                }
                parent[edge.to] = u;
                max1[edge.to] = max1[u];
                max2[edge.to] = max2[u];
                max1Edge[edge.to] = max1Edge[u];
                max2Edge[edge.to] = max2Edge[u];

                if (edge.weight > max1[edge.to]) {
                    max2[edge.to] = max1[edge.to];
                    max2Edge[edge.to] = max1Edge[edge.to];
                    max1[edge.to] = edge.weight;
                    max1Edge[edge.to] = edge.edgeId;
                } else if (edge.weight < max1[edge.to] &&
                           edge.weight > max2[edge.to]) {
                    max2[edge.to] = edge.weight;
                    max2Edge[edge.to] = edge.edgeId;
                }
                stack.push_back(edge.to);
            }
        }

        for (const Graph::Edge* extra :
             extraAtVertex[static_cast<std::size_t>(root)]) {
            const int v = extra->v;
            if (parent[v] == -1 || v == root) {
                continue;
            }

            int removedEdge = -1;
            long long removedWeight = NEG_INF;

            if (strict) {
                if (max1Edge[v] != -1 && max1[v] < extra->weight) {
                    removedEdge = max1Edge[v];
                    removedWeight = max1[v];
                } else if (max2Edge[v] != -1 && max2[v] < extra->weight) {
                    removedEdge = max2Edge[v];
                    removedWeight = max2[v];
                }
            } else if (max1Edge[v] != -1) {
                removedEdge = max1Edge[v];
                removedWeight = max1[v];
            }

            if (removedEdge == -1) {
                continue;
            }

            const long long candidateWeight =
                mst.totalWeight + extra->weight - removedWeight;
            if (candidateWeight < bestWeight) {
                bestWeight = candidateWeight;
                bestAddedEdge = extra->id;
                bestRemovedEdge = removedEdge;
            }
        }
    }

    if (bestAddedEdge == -1) {
        return result;
    }

    result.exists = true;
    result.totalWeight = bestWeight;
    result.addedEdgeId = bestAddedEdge;
    result.removedEdgeId = bestRemovedEdge;
    result.edgeIds = mst.edgeIds;
    const auto removeIt =
        std::find(result.edgeIds.begin(), result.edgeIds.end(), bestRemovedEdge);
    if (removeIt != result.edgeIds.end()) {
        result.edgeIds.erase(removeIt);
    }
    result.edgeIds.push_back(bestAddedEdge);
    return result;
}

}  // namespace mstlab
