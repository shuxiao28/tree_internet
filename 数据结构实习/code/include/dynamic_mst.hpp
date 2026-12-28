#pragma once

#include "graph.hpp"
#include "mst.hpp"
#include "reliability.hpp"

#include <unordered_set>
#include <vector>

namespace mstlab {

struct VertexRepairSummary {
    bool connected = false;
    bool mstExists = false;
    long long totalWeight = 0;
    std::vector<int> mstEdgeIds;
};

// 动态 MST 维护引擎：构造时缓存初始 MST 和非树边的排序结果，
// 之后面对单边/单点故障时不再重新排序或重跑 Prim/Kruskal。
// graph 和 initialMst 的生命周期必须覆盖本对象。
class DynamicMSTEngine {
public:
    DynamicMSTEngine(const Graph& graph, const MSTResult& initialMst);

    bool valid() const noexcept { return valid_; }

    EdgeFailureResult analyzeEdgeFailure(int edgeId) const;

    // 只返回修复后的 MST 摘要，不构造剩余图，适合故障加速比实验。
    VertexRepairSummary repairVertex(int vertexId) const;

    // 供界面使用：在 repairVertex 的基础上补齐剩余图和顶点映射。
    VertexFailureResult analyzeVertexFailure(int vertexId) const;

private:
    const Graph& graph_;
    const MSTResult& initialMst_;
    bool valid_ = false;
    std::unordered_set<int> allEdgeIds_;
    std::unordered_set<int> mstEdgeIds_;
    std::vector<Graph::Edge> mstEdges_;
    std::vector<Graph::Edge> sortedNonTreeEdges_;
};

}  // namespace mstlab
