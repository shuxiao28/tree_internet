#include "graph.hpp"
#include "mst.hpp"
#include "reliability.hpp"
#include "second_mst.hpp"

#include <cstddef>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

using namespace mstlab;

namespace {

void printEdgeIds(const Graph& graph, const std::vector<int>& edgeIds) {
    std::cout << "[";
    for (std::size_t i = 0; i < edgeIds.size(); ++i) {
        if (i != 0) {
            std::cout << ", ";
        }
        std::cout << edgeIds[i];
        const auto edge = graph.findEdge(edgeIds[i]);
        if (edge.has_value()) {
            std::cout << "(" << edge->u << "-" << edge->v << ", w="
                      << edge->weight << ")";
        }
    }
    std::cout << "]";
}

void printMST(const Graph& graph, const MSTSolver& solver) {
    const MSTResult result = solver.solve(graph, true);

    std::cout << "\n" << solver.name() << ":\n";
    std::cout << "  connected = " << std::boolalpha << result.connected
              << ", totalWeight = " << result.totalWeight
              << ", elapsedMs = " << result.elapsedMs << "\n";
    std::cout << "  edges = ";
    printEdgeIds(graph, result.edgeIds);
    std::cout << "\n  events = " << result.events.size() << "\n";
}

void printEdgeFailure(
    const Graph& graph, const MSTResult& mst, int edgeId) {
    const ReliabilityAnalyzer analyzer;
    const EdgeFailureResult result = analyzer.analyzeEdgeFailure(graph, edgeId, mst);
    std::cout << "  edge " << edgeId << ": " << result.message << "\n";
    if (result.connectedAfterFailure) {
        std::cout << "    newWeight = " << result.totalWeight
                  << ", replacement = " << result.replacementEdgeId
                  << ", edgeIds = ";
        printEdgeIds(graph, result.mstEdgeIds);
        std::cout << "\n";
    }
}

void printVertexFailure(
    const Graph& graph, const MSTResult& mst, int vertexId) {
    const ReliabilityAnalyzer analyzer;
    const VertexFailureResult result =
        analyzer.analyzeVertexFailure(graph, vertexId, mst);
    std::cout << "  vertex " << vertexId << ": " << result.message << "\n";
    if (!result.connectedAfterFailure) {
        std::cout << "    remaining component ids = [";
        for (std::size_t i = 0; i < result.componentIds.size(); ++i) {
            if (i != 0) {
                std::cout << ", ";
            }
            std::cout << result.componentIds[i];
        }
        std::cout << "]\n";
    } else {
        std::cout << "    remaining graph n = "
                  << result.remainingGraph.vertexCount()
                  << ", new MST weight = " << result.mst.totalWeight
                  << ", edgeIds = ";
        printEdgeIds(graph, result.mst.edgeIds);
        std::cout << "\n";
    }
}

}  // namespace

int main() {
    // 一张包含桥边的示例网络：
    // 0--1--2--0 是三角形，2--3 是桥，3--4--5--3 是三角形。
    Graph graph(6);
    graph.addEdge(0, 1, 4);  // id 0
    graph.addEdge(1, 2, 1);  // id 1
    graph.addEdge(2, 0, 3);  // id 2
    graph.addEdge(2, 3, 2);  // id 3
    graph.addEdge(3, 4, 5);  // id 4
    graph.addEdge(4, 5, 2);  // id 5
    graph.addEdge(5, 3, 7);  // id 6

    std::cout << "Dynamic MST / network reliability demo\n";
    std::cout << "n = " << graph.vertexCount()
              << ", m = " << graph.edgeCount() << "\n";

    const PrimSolver prim;
    const HeapPrimSolver heapPrim;
    const DensePrimSolver densePrim;
    const KruskalSolver kruskal;
    printMST(graph, prim);
    printMST(graph, heapPrim);
    printMST(graph, densePrim);
    printMST(graph, kruskal);

    const MSTResult mst = kruskal.solve(graph, false);

    const SecondMSTSolver secondMstSolver;
    const SecondMSTResult strictSecond = secondMstSolver.solve(graph, mst, true);
    const SecondMSTResult nonStrictSecond = secondMstSolver.solve(graph, mst, false);

    std::cout << "\nSecond MST:\n";
    std::cout << "  strict:    exists = " << strictSecond.exists
              << ", weight = " << strictSecond.totalWeight << "\n";
    std::cout << "  non-strict: exists = " << nonStrictSecond.exists
              << ", weight = " << nonStrictSecond.totalWeight << "\n";

    const ReliabilityAnalyzer analyzer;
    const RedundancyInfo redundancy = analyzer.analyzeRedundancy(graph, mst);
    std::cout << "\nReliability analysis:\n";
    std::cout << "  components = " << redundancy.componentCount
              << ", cycleRank = " << redundancy.cycleRank
              << ", nonTreeEdges = " << redundancy.nonTreeEdgeCount
              << ", nonTreeRatio = " << std::fixed << std::setprecision(4)
              << redundancy.nonTreeEdgeRatio << "\n";
    std::cout << "  edgeRedundancyRate = "
              << redundancy.edgeRedundancyRatePercent << "%, bridgeRatio = "
              << redundancy.bridgeRatioPercent << "%, averageRecoveryIncrement = "
              << redundancy.averageRecoveryIncrement << "\n";
    std::cout << "  strictSecondMargin = "
              << redundancy.strictSecondMstMarginPercent
              << "%, nonStrictSecondMargin = "
              << redundancy.nonStrictSecondMstMarginPercent << "%\n";
    std::cout << "  bridges = [";
    for (std::size_t i = 0; i < redundancy.bridgeEdgeIds.size(); ++i) {
        if (i != 0) {
            std::cout << ", ";
        }
        std::cout << redundancy.bridgeEdgeIds[i];
    }
    std::cout << "]\n";
    std::cout << "  cutVertices = [";
    for (std::size_t i = 0; i < redundancy.cutVertexIds.size(); ++i) {
        if (i != 0) {
            std::cout << ", ";
        }
        std::cout << redundancy.cutVertexIds[i];
    }
    std::cout << "]\n";

    std::cout << "\nSingle edge failure examples:\n";
    printEdgeFailure(graph, mst, 1);  // 树边，可替换
    printEdgeFailure(graph, mst, 0);  // 非树边，MST 不变
    printEdgeFailure(graph, mst, 3);  // 桥边，故障后不连通

    std::cout << "\nSingle vertex failure examples:\n";
    printVertexFailure(graph, mst, 2);  // 删除后不连通
    printVertexFailure(graph, mst, 4);  // 删除后仍连通

    std::cout << "\nCore library smoke test finished.\n";
    return 0;
}
