#pragma once

#include "graph.hpp"
#include "mst.hpp"

#include <string>
#include <vector>

namespace mstlab {

struct RedundancyInfo {
    int vertexCount = 0;
    int edgeCount = 0;
    int componentCount = 0;
    int bridgeCount = 0;
    int cutVertexCount = 0;
    long long forestEdgeCount = 0;
    long long cycleRank = 0;
    long long nonTreeEdgeCount = 0;
    double nonTreeEdgeRatio = 0.0;
    double edgeRedundancyRatePercent = 0.0;
    double bridgeRatioPercent = 0.0;
    int recoveryEdgeCount = 0;
    double averageRecoveryIncrement = 0.0;
    bool strictSecondMstExists = false;
    bool nonStrictSecondMstExists = false;
    double strictSecondMstMarginPercent = 0.0;
    double nonStrictSecondMstMarginPercent = 0.0;
    std::vector<int> bridgeEdgeIds;
    std::vector<int> cutVertexIds;
    std::vector<int> componentIds;
};

struct EdgeFailureResult {
    int failedEdgeId = -1;
    bool connectedAfterFailure = false;
    bool mstChanged = false;
    int replacementEdgeId = -1;
    long long totalWeight = 0;
    std::vector<int> mstEdgeIds;
    std::string message;
};

struct VertexFailureResult {
    int failedVertex = -1;
    bool connectedAfterFailure = false;
    bool mstExists = false;
    Graph remainingGraph;
    // 新图顶点编号 -> 原图顶点编号。
    std::vector<int> newToOldVertex;
    // 原图顶点编号 -> 新图顶点编号；故障顶点为 -1。
    std::vector<int> oldToNewVertex;
    std::vector<int> componentIds;
    MSTResult mst;
    std::string message;
};

class ReliabilityAnalyzer {
public:
    // 原图中的桥边（删除后连通分量数增加的边）。
    std::vector<int> findBridges(const Graph& graph) const;

    // 割点（Tarjan）。
    std::vector<int> findCutVertices(const Graph& graph) const;

    // 环秩、非树边数、桥边、割点、容灾增量代价、次小余量等指标。
    // 不传 initialMst 时内部先用 Kruskal 求一个 MST。
    RedundancyInfo analyzeRedundancy(const Graph& graph) const;
    RedundancyInfo analyzeRedundancy(
        const Graph& graph, const MSTResult& initialMst) const;

    // 故障分析便捷包装；批量分析请直接使用 DynamicMSTEngine。
    EdgeFailureResult analyzeEdgeFailure(
        const Graph& graph, int edgeId, const MSTResult& initialMst) const;

    VertexFailureResult analyzeVertexFailure(
        const Graph& graph, int vertexId, const MSTResult& initialMst) const;
};

}  // namespace mstlab
