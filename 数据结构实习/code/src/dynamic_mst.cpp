#include "dynamic_mst.hpp"

#include "union_find.hpp"

#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>

namespace mstlab {

DynamicMSTEngine::DynamicMSTEngine(
    const Graph& graph, const MSTResult& initialMst)
    : graph_(graph), initialMst_(initialMst) {
    const int n = graph_.vertexCount();
    if (!initialMst_.connected ||
        static_cast<int>(initialMst_.edgeIds.size()) != n - 1) {
        return;
    }

    for (const Graph::Edge& edge : graph_.edges()) {
        allEdgeIds_.insert(edge.id);
    }

    for (int edgeId : initialMst_.edgeIds) {
        const std::optional<Graph::Edge> edge = graph_.findEdge(edgeId);
        if (!edge.has_value() || !mstEdgeIds_.insert(edgeId).second) {
            allEdgeIds_.clear();
            mstEdgeIds_.clear();
            mstEdges_.clear();
            return;
        }
        mstEdges_.push_back(*edge);
    }

    for (const Graph::Edge& edge : graph_.edges()) {
        if (mstEdgeIds_.find(edge.id) == mstEdgeIds_.end()) {
            sortedNonTreeEdges_.push_back(edge);
        }
    }
    std::sort(
        sortedNonTreeEdges_.begin(), sortedNonTreeEdges_.end(),
        [](const Graph::Edge& a, const Graph::Edge& b) {
            if (a.weight != b.weight) {
                return a.weight < b.weight;
            }
            return a.id < b.id;
        });
    valid_ = true;
}

EdgeFailureResult DynamicMSTEngine::analyzeEdgeFailure(int edgeId) const {
    EdgeFailureResult result;
    result.failedEdgeId = edgeId;

    if (!valid_) {
        result.message = "初始 MST 无效，无法分析单边故障";
        return result;
    }

    if (allEdgeIds_.find(edgeId) == allEdgeIds_.end()) {
        result.message = "边 " + std::to_string(edgeId) + " 不存在";
        return result;
    }

    // 非树边故障：O(1) 判断，当前 MST 不受影响。
    if (mstEdgeIds_.find(edgeId) == mstEdgeIds_.end()) {
        result.connectedAfterFailure = true;
        result.mstChanged = false;
        result.totalWeight = initialMst_.totalWeight;
        result.mstEdgeIds = initialMst_.edgeIds;
        result.message =
            "边 " + std::to_string(edgeId) + " 不在 MST 中，删除后 MST 不变";
        return result;
    }

    const int n = graph_.vertexCount();
    UnionFind uf(n);
    long long failedWeight = 0;
    for (const Graph::Edge& edge : mstEdges_) {
        if (edge.id == edgeId) {
            failedWeight = edge.weight;
            continue;
        }
        uf.unite(edge.u, edge.v);
    }

    if (uf.componentCount() != 2) {
        result.message = "初始 MST 结构无效，无法确定故障割";
        return result;
    }

    // 非树边已经按权值预排序，第一条跨割边就是最小替补边。
    for (const Graph::Edge& candidate : sortedNonTreeEdges_) {
        if (uf.find(candidate.u) == uf.find(candidate.v)) {
            continue;
        }

        result.connectedAfterFailure = true;
        result.mstChanged = true;
        result.replacementEdgeId = candidate.id;
        result.totalWeight = initialMst_.totalWeight - failedWeight +
                             candidate.weight;
        result.mstEdgeIds = initialMst_.edgeIds;
        result.mstEdgeIds.erase(
            std::find(
                result.mstEdgeIds.begin(), result.mstEdgeIds.end(), edgeId));
        result.mstEdgeIds.push_back(candidate.id);
        result.message =
            "边 " + std::to_string(edgeId) + " 故障，使用边 " +
            std::to_string(candidate.id) + " 替换，新 MST 权值为 " +
            std::to_string(result.totalWeight);
        return result;
    }

    result.connectedAfterFailure = false;
    result.mstChanged = false;
    result.message =
        "边 " + std::to_string(edgeId) + " 故障后网络不连通，没有可用的跨割替换边";
    return result;
}

VertexRepairSummary DynamicMSTEngine::repairVertex(int vertexId) const {
    VertexRepairSummary summary;
    const int n = graph_.vertexCount();
    if (!valid_ || vertexId < 0 || vertexId >= n || n <= 1) {
        return summary;
    }

    UnionFind uf(n);
    long long keptWeight = 0;
    std::vector<int> keptEdges;

    for (const Graph::Edge& edge : mstEdges_) {
        if (edge.u == vertexId || edge.v == vertexId) {
            continue;
        }
        keptWeight += edge.weight;
        keptEdges.push_back(edge.id);
        uf.unite(edge.u, edge.v);
    }

    // 删除顶点后，故障顶点本身在并查集中保持为单独分量。
    // 其余顶点全部连通时，总分量数应恰好为 2。
    if (n == 2) {
        summary.connected = true;
        summary.mstExists = true;
        summary.totalWeight = keptWeight;
        summary.mstEdgeIds = std::move(keptEdges);
        return summary;
    }

    long long repairedWeight = keptWeight;
    std::vector<int> repairedEdges = keptEdges;
    for (const Graph::Edge& candidate : sortedNonTreeEdges_) {
        if (uf.componentCount() == 2) {
            break;
        }
        if (candidate.u == vertexId || candidate.v == vertexId) {
            continue;
        }
        if (uf.unite(candidate.u, candidate.v)) {
            repairedWeight += candidate.weight;
            repairedEdges.push_back(candidate.id);
        }
    }

    if (uf.componentCount() != 2) {
        return summary;
    }

    summary.connected = true;
    summary.mstExists = true;
    summary.totalWeight = repairedWeight;
    summary.mstEdgeIds = std::move(repairedEdges);
    return summary;
}

VertexFailureResult DynamicMSTEngine::analyzeVertexFailure(
    int vertexId) const {
    VertexFailureResult result;
    result.failedVertex = vertexId;
    const int n = graph_.vertexCount();
    if (vertexId < 0 || vertexId >= n) {
        result.message = "顶点 " + std::to_string(vertexId) + " 不存在";
        return result;
    }

    const VertexRepairSummary summary = repairVertex(vertexId);
    result.remainingGraph = graph_.withoutVertex(vertexId);
    result.oldToNewVertex.assign(static_cast<std::size_t>(n), -1);
    result.newToOldVertex.reserve(static_cast<std::size_t>(n - 1));
    for (int oldVertex = 0; oldVertex < n; ++oldVertex) {
        if (oldVertex == vertexId) {
            continue;
        }
        result.oldToNewVertex[oldVertex] =
            static_cast<int>(result.newToOldVertex.size());
        result.newToOldVertex.push_back(oldVertex);
    }
    result.componentIds = result.remainingGraph.connectedComponents();

    if (!summary.mstExists) {
        result.connectedAfterFailure = false;
        result.mstExists = false;
        result.message = "顶点 " + std::to_string(vertexId) +
                         " 故障后图不连通，无法得到生成树";
        return result;
    }

    result.connectedAfterFailure = true;
    result.mstExists = true;
    result.mst.connected = true;
    result.mst.totalWeight = summary.totalWeight;
    result.mst.edgeIds = summary.mstEdgeIds;
    result.mst.message = "顶点故障后 MST 已增量修复";
    result.message = "顶点 " + std::to_string(vertexId) +
                     " 故障后图仍连通，新 MST 权值为 " +
                     std::to_string(summary.totalWeight);
    return result;
}

}  // namespace mstlab
