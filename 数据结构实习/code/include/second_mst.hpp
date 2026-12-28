#pragma once

#include "graph.hpp"
#include "mst.hpp"

#include <vector>

namespace mstlab {

struct SecondMSTResult {
    bool exists = false;
    bool strict = true;
    long long totalWeight = 0;
    std::vector<int> edgeIds;
    int addedEdgeId = -1;
    int removedEdgeId = -1;
};

// 在已求出的 MST 上计算次小生成树。
// strict=true：权值必须严格大于 MST；strict=false：允许权值等于 MST。
class SecondMSTSolver {
public:
    SecondMSTResult solve(const Graph& graph, const MSTResult& mst, bool strict = true) const;
};

}  // namespace mstlab
