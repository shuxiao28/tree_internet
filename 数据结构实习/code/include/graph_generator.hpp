#pragma once

#include "graph.hpp"

namespace mstlab {

// 生成一个连通的简单无向带权图。
// n：顶点数；m：边数，必须满足 n-1 <= m <= n(n-1)/2。
// 生成过程先构造一棵随机生成树，再添加不重复的随机边，因此保证连通。
Graph generateRandomConnectedGraph(
    int n,
    int m,
    unsigned seed,
    long long minWeight = 1,
    long long maxWeight = 100);

}  // namespace mstlab
