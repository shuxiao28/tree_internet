#include "reliability.hpp"

#include "dynamic_mst.hpp"
#include "second_mst.hpp"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <unordered_set>
#include <vector>

namespace mstlab {

std::vector<int> ReliabilityAnalyzer::findBridges(const Graph& graph) const {
    const int n = graph.vertexCount();
    std::vector<int> discovery(static_cast<std::size_t>(n), -1);
    std::vector<int> low(static_cast<std::size_t>(n), 0);
    std::vector<int> bridges;
    int timer = 0;

    std::function<void(int, int)> dfs = [&](int u, int parentEdgeId) {
        discovery[u] = low[u] = timer++;

        for (const Graph::Adjacent& edge : graph.adjacency()[u]) {
            if (edge.edgeId == parentEdgeId) {
                continue;
            }
            if (discovery[edge.to] != -1) {
                low[u] = std::min(low[u], discovery[edge.to]);
            } else {
                dfs(edge.to, edge.edgeId);
                low[u] = std::min(low[u], low[edge.to]);
                if (low[edge.to] > discovery[u]) {
                    bridges.push_back(edge.edgeId);
                }
            }
        }
    };

    for (int start = 0; start < n; ++start) {
        if (discovery[start] == -1) {
            dfs(start, -1);
        }
    }

    std::sort(bridges.begin(), bridges.end());
    return bridges;
}

std::vector<int> ReliabilityAnalyzer::findCutVertices(const Graph& graph) const {
    const int n = graph.vertexCount();
    std::vector<int> discovery(static_cast<std::size_t>(n), -1);
    std::vector<int> low(static_cast<std::size_t>(n), 0);
    std::vector<char> isCut(static_cast<std::size_t>(n), 0);
    int timer = 0;

    std::function<void(int, int, int)> dfs =
        [&](int u, int parentEdgeId, int parentVertex) {
            discovery[u] = low[u] = timer++;
            int childCount = 0;

            for (const Graph::Adjacent& edge : graph.adjacency()[u]) {
                if (edge.edgeId == parentEdgeId) {
                    continue;
                }
                if (discovery[edge.to] != -1) {
                    low[u] = std::min(low[u], discovery[edge.to]);
                } else {
                    ++childCount;
                    dfs(edge.to, edge.edgeId, u);
                    low[u] = std::min(low[u], low[edge.to]);
                    if (parentVertex != -1 && low[edge.to] >= discovery[u]) {
                        isCut[static_cast<std::size_t>(u)] = 1;
                    }
                }
            }

            if (parentVertex == -1 && childCount > 1) {
                isCut[static_cast<std::size_t>(u)] = 1;
            }
        };

    for (int start = 0; start < n; ++start) {
        if (discovery[start] == -1) {
            dfs(start, -1, -1);
        }
    }

    std::vector<int> cuts;
    for (int vertex = 0; vertex < n; ++vertex) {
        if (isCut[static_cast<std::size_t>(vertex)]) {
            cuts.push_back(vertex);
        }
    }
    return cuts;
}

RedundancyInfo ReliabilityAnalyzer::analyzeRedundancy(
    const Graph& graph) const {
    KruskalSolver solver;
    const MSTResult mst = solver.solve(graph, false);
    return analyzeRedundancy(graph, mst);
}

RedundancyInfo ReliabilityAnalyzer::analyzeRedundancy(
    const Graph& graph, const MSTResult& initialMst) const {
    RedundancyInfo info;
    info.vertexCount = graph.vertexCount();
    info.edgeCount = graph.edgeCount();
    info.componentIds = graph.connectedComponents();

    if (!info.componentIds.empty()) {
        info.componentCount =
            *std::max_element(info.componentIds.begin(), info.componentIds.end()) +
            1;
    }

    info.forestEdgeCount =
        static_cast<long long>(info.vertexCount) - info.componentCount;
    info.cycleRank = static_cast<long long>(info.edgeCount) -
                     info.vertexCount + info.componentCount;
    info.nonTreeEdgeCount = info.cycleRank;
    if (info.edgeCount > 0) {
        info.nonTreeEdgeRatio =
            static_cast<double>(info.nonTreeEdgeCount) / info.edgeCount;
        info.edgeRedundancyRatePercent = info.nonTreeEdgeRatio * 100.0;
    }

    info.bridgeEdgeIds = findBridges(graph);
    info.bridgeCount = static_cast<int>(info.bridgeEdgeIds.size());
    if (info.vertexCount > 1) {
        info.bridgeRatioPercent =
            static_cast<double>(info.bridgeCount) /
            (info.vertexCount - 1) * 100.0;
    }

    info.cutVertexIds = findCutVertices(graph);
    info.cutVertexCount = static_cast<int>(info.cutVertexIds.size());

    if (initialMst.connected) {
        // 平均容灾增量代价：对所有非桥树边模拟单边故障。
        const std::unordered_set<int> bridgeSet(
            info.bridgeEdgeIds.begin(), info.bridgeEdgeIds.end());
        const DynamicMSTEngine engine(graph, initialMst);
        double totalIncrement = 0.0;
        for (int edgeId : initialMst.edgeIds) {
            if (bridgeSet.find(edgeId) != bridgeSet.end()) {
                continue;
            }
            const EdgeFailureResult failure = engine.analyzeEdgeFailure(edgeId);
            if (failure.connectedAfterFailure && failure.mstChanged) {
                totalIncrement +=
                    static_cast<double>(failure.totalWeight - initialMst.totalWeight);
                ++info.recoveryEdgeCount;
            }
        }
        if (info.recoveryEdgeCount > 0) {
            info.averageRecoveryIncrement =
                totalIncrement / info.recoveryEdgeCount;
        }

        const SecondMSTSolver secondMstSolver;
        const SecondMSTResult strictSecond =
            secondMstSolver.solve(graph, initialMst, true);
        const SecondMSTResult nonStrictSecond =
            secondMstSolver.solve(graph, initialMst, false);

        info.strictSecondMstExists = strictSecond.exists;
        info.nonStrictSecondMstExists = nonStrictSecond.exists;
        if (initialMst.totalWeight > 0) {
            if (strictSecond.exists) {
                info.strictSecondMstMarginPercent =
                    static_cast<double>(strictSecond.totalWeight -
                                        initialMst.totalWeight) /
                    initialMst.totalWeight * 100.0;
            }
            if (nonStrictSecond.exists) {
                info.nonStrictSecondMstMarginPercent =
                    static_cast<double>(nonStrictSecond.totalWeight -
                                        initialMst.totalWeight) /
                    initialMst.totalWeight * 100.0;
            }
        } else if (strictSecond.exists || nonStrictSecond.exists) {
            info.strictSecondMstMarginPercent = 0.0;
            info.nonStrictSecondMstMarginPercent = 0.0;
        }
    }

    return info;
}

EdgeFailureResult ReliabilityAnalyzer::analyzeEdgeFailure(
    const Graph& graph, int edgeId, const MSTResult& initialMst) const {
    const DynamicMSTEngine engine(graph, initialMst);
    return engine.analyzeEdgeFailure(edgeId);
}

VertexFailureResult ReliabilityAnalyzer::analyzeVertexFailure(
    const Graph& graph, int vertexId, const MSTResult& initialMst) const {
    const DynamicMSTEngine engine(graph, initialMst);
    return engine.analyzeVertexFailure(vertexId);
}

}  // namespace mstlab
