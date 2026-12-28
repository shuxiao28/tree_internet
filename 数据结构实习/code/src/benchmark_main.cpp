#include "dynamic_mst.hpp"
#include "graph_generator.hpp"
#include "mst.hpp"
#include "union_find.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

using namespace mstlab;

namespace {

double median(std::vector<double> values) {
    if (values.empty()) {
        return 0.0;
    }
    std::sort(values.begin(), values.end());
    const std::size_t n = values.size();
    return n % 2 == 1 ? values[n / 2]
                      : (values[n / 2 - 1] + values[n / 2]) / 2.0;
}

struct FullMstResult {
    bool connected = false;
    long long totalWeight = 0;
};

// 从零重跑 Kruskal，跳过指定边。
FullMstResult fullKruskalSkipEdge(const Graph& graph, int skippedEdgeId) {
    std::vector<Graph::Edge> edges = graph.edges();
    std::sort(
        edges.begin(), edges.end(),
        [](const Graph::Edge& a, const Graph::Edge& b) {
            return a.weight != b.weight ? a.weight < b.weight : a.id < b.id;
        });

    UnionFind uf(graph.vertexCount());
    long long total = 0;
    for (const Graph::Edge& edge : edges) {
        if (edge.id == skippedEdgeId) {
            continue;
        }
        if (uf.unite(edge.u, edge.v)) {
            total += edge.weight;
        }
    }
    return FullMstResult{uf.componentCount() == 1, total};
}

// 从零重跑 Kruskal，删除指定顶点及其关联边。
FullMstResult fullKruskalSkipVertex(const Graph& graph, int skippedVertex) {
    std::vector<Graph::Edge> edges = graph.edges();
    std::sort(
        edges.begin(), edges.end(),
        [](const Graph::Edge& a, const Graph::Edge& b) {
            return a.weight != b.weight ? a.weight < b.weight : a.id < b.id;
        });

    const int n = graph.vertexCount();
    UnionFind uf(n);
    long long total = 0;
    for (const Graph::Edge& edge : edges) {
        if (edge.u == skippedVertex || edge.v == skippedVertex) {
            continue;
        }
        if (uf.unite(edge.u, edge.v)) {
            total += edge.weight;
        }
    }
    const bool connected =
        n > 1 && uf.componentCount() == 2;
    return FullMstResult{connected, total};
}

double measureSolverMs(
    const MSTSolver& solver, const Graph& graph, int repeats) {
    std::vector<double> times;
    for (int i = 0; i < repeats; ++i) {
        const auto start = std::chrono::steady_clock::now();
        const MSTResult result = solver.solve(graph, false);
        const auto end = std::chrono::steady_clock::now();
        (void)result;
        times.push_back(
            std::chrono::duration<double, std::milli>(end - start).count());
    }
    return median(times);
}

}  // namespace

int main(int argc, char* argv[]) {
    bool quick = false;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--quick") {
            quick = true;
        }
    }

    const std::vector<int> sparseSizes =
        quick ? std::vector<int>{200, 400, 800}
              : std::vector<int>{500, 1000, 2000, 5000};
    const std::vector<int> denseSizes =
        quick ? std::vector<int>{80, 160, 320}
              : std::vector<int>{200, 500, 1000, 2000};
    const int mstRepeats = 3;

    std::ofstream mstCsv("benchmark_mst.csv");
    mstCsv << "experiment,graph_type,V,E,algorithm,median_ms,weight,weight_match\n";
    std::cout << "=== 实验一：稀疏图 E=3V ===\n";
    for (int n : sparseSizes) {
        const int m = 3 * n;
        const Graph graph = generateRandomConnectedGraph(
            n, m, 20261228u + static_cast<unsigned>(n), 1, 1000);
        const KruskalSolver kruskal;
        const HeapPrimSolver heapPrim;
        const DensePrimSolver densePrim;

        const MSTResult kruskalResult = kruskal.solve(graph, false);
        const MSTResult heapResult = heapPrim.solve(graph, false);
        const MSTResult denseResult = densePrim.solve(graph, false);
        const bool weightMatch =
            kruskalResult.connected && heapResult.connected &&
            denseResult.connected &&
            kruskalResult.totalWeight == heapResult.totalWeight &&
            kruskalResult.totalWeight == denseResult.totalWeight;

        const double kruskalMs = measureSolverMs(kruskal, graph, mstRepeats);
        const double heapMs = measureSolverMs(heapPrim, graph, mstRepeats);
        const double denseMs = measureSolverMs(densePrim, graph, mstRepeats);
        std::cout << "V=" << n << " E=" << m << "  Kruskal=" << kruskalMs
                  << "ms  HeapPrim=" << heapMs << "ms  DensePrim=" << denseMs
                  << "ms  match=" << weightMatch << "\n";

        mstCsv << "sparse,sparse," << n << ',' << m << ",Kruskal," << kruskalMs
               << ',' << kruskalResult.totalWeight << ',' << weightMatch << '\n';
        mstCsv << "sparse,sparse," << n << ',' << m << ",HeapPrim," << heapMs
               << ',' << heapResult.totalWeight << ',' << weightMatch << '\n';
        mstCsv << "sparse,sparse," << n << ',' << m << ",DensePrim," << denseMs
               << ',' << denseResult.totalWeight << ',' << weightMatch << '\n';
    }

    std::cout << "\n=== 实验二：稠密图 E=V(V-1)/4 ===\n";
    for (int n : denseSizes) {
        const int m = n * (n - 1) / 4;
        const Graph graph = generateRandomConnectedGraph(
            n, m, 30261228u + static_cast<unsigned>(n), 1, 1000);
        const KruskalSolver kruskal;
        const HeapPrimSolver heapPrim;
        const DensePrimSolver densePrim;

        const MSTResult kruskalResult = kruskal.solve(graph, false);
        const MSTResult heapResult = heapPrim.solve(graph, false);
        const MSTResult denseResult = densePrim.solve(graph, false);
        const bool weightMatch =
            kruskalResult.connected && heapResult.connected &&
            denseResult.connected &&
            kruskalResult.totalWeight == heapResult.totalWeight &&
            kruskalResult.totalWeight == denseResult.totalWeight;

        const double kruskalMs = measureSolverMs(kruskal, graph, mstRepeats);
        const double heapMs = measureSolverMs(heapPrim, graph, mstRepeats);
        const double denseMs = measureSolverMs(densePrim, graph, mstRepeats);
        std::cout << "V=" << n << " E=" << m << "  Kruskal=" << kruskalMs
                  << "ms  HeapPrim=" << heapMs << "ms  DensePrim=" << denseMs
                  << "ms  match=" << weightMatch << "\n";

        mstCsv << "dense,dense," << n << ',' << m << ",Kruskal," << kruskalMs
               << ',' << kruskalResult.totalWeight << ',' << weightMatch << '\n';
        mstCsv << "dense,dense," << n << ',' << m << ",HeapPrim," << heapMs
               << ',' << heapResult.totalWeight << ',' << weightMatch << '\n';
        mstCsv << "dense,dense," << n << ',' << m << ",DensePrim," << denseMs
               << ',' << denseResult.totalWeight << ',' << weightMatch << '\n';
    }

    const int dynamicN = quick ? 300 : 2000;
    const int dynamicM = quick ? 1500 : 10000;
    const Graph dynamicGraph = generateRandomConnectedGraph(
        dynamicN, dynamicM, 40261228u + static_cast<unsigned>(dynamicN), 1, 1000);
    KruskalSolver kruskal;
    const MSTResult initialMst = kruskal.solve(dynamicGraph, false);
    DynamicMSTEngine engine(dynamicGraph, initialMst);

    std::mt19937 rng(20261228u);
    std::vector<int> edgeIds;
    edgeIds.reserve(static_cast<std::size_t>(dynamicGraph.edgeCount()));
    for (const Graph::Edge& edge : dynamicGraph.edges()) {
        edgeIds.push_back(edge.id);
    }
    std::shuffle(edgeIds.begin(), edgeIds.end(), rng);

    std::vector<int> vertices(static_cast<std::size_t>(dynamicN));
    for (int i = 0; i < dynamicN; ++i) {
        vertices[static_cast<std::size_t>(i)] = i;
    }
    std::shuffle(vertices.begin(), vertices.end(), rng);

    int edgeFailures = 0;
    int vertexFailures = 0;
    bool oraclePass = true;
    int edgeOracleCount = 0;
    int vertexOracleCount = 0;

    // Oracle 校验：100 条随机边、50 个随机顶点。
    const int edgeOracleTotal = std::min(100, static_cast<int>(edgeIds.size()));
    for (int i = 0; i < edgeOracleTotal; ++i) {
        const int edgeId = edgeIds[static_cast<std::size_t>(i)];
        const EdgeFailureResult local = engine.analyzeEdgeFailure(edgeId);
        const FullMstResult full =
            fullKruskalSkipEdge(dynamicGraph, edgeId);
        if (local.connectedAfterFailure != full.connected ||
            (full.connected && local.totalWeight != full.totalWeight)) {
            oraclePass = false;
        }
        ++edgeOracleCount;
    }
    const int vertexOracleTotal =
        std::min(50, static_cast<int>(vertices.size()));
    for (int i = 0; i < vertexOracleTotal; ++i) {
        const int vertex = vertices[static_cast<std::size_t>(i)];
        const VertexRepairSummary local = engine.repairVertex(vertex);
        const FullMstResult full =
            fullKruskalSkipVertex(dynamicGraph, vertex);
        if (local.connected != full.connected ||
            (full.connected && local.totalWeight != full.totalWeight)) {
            oraclePass = false;
        }
        ++vertexOracleCount;
    }
    std::cout << "\n=== Oracle 校验 ===\n";
    std::cout << "edge faults: " << edgeOracleCount
              << ", vertex faults: " << vertexOracleCount
              << ", oraclePass=" << oraclePass << "\n";

    std::ofstream dynamicCsv("benchmark_dynamic.csv");
    dynamicCsv << "type,index,local_us,full_us\n";
    double localEdgeTotalUs = 0.0;
    double fullEdgeTotalUs = 0.0;
    double localVertexTotalUs = 0.0;
    double fullVertexTotalUs = 0.0;

    const int edgeSpeedCount = std::min(100, static_cast<int>(edgeIds.size()));
    for (int i = 0; i < edgeSpeedCount; ++i) {
        const int edgeId = edgeIds[static_cast<std::size_t>(i)];
        const auto localStart = std::chrono::steady_clock::now();
        const EdgeFailureResult local = engine.analyzeEdgeFailure(edgeId);
        const auto localEnd = std::chrono::steady_clock::now();
        const auto fullStart = std::chrono::steady_clock::now();
        const FullMstResult full = fullKruskalSkipEdge(dynamicGraph, edgeId);
        const auto fullEnd = std::chrono::steady_clock::now();
        (void)local;
        (void)full;
        const double localUs =
            std::chrono::duration<double, std::micro>(localEnd - localStart).count();
        const double fullUs =
            std::chrono::duration<double, std::micro>(fullEnd - fullStart).count();
        localEdgeTotalUs += localUs;
        fullEdgeTotalUs += fullUs;
        dynamicCsv << "edge," << edgeId << ',' << localUs << ',' << fullUs << '\n';
        ++edgeFailures;
    }

    const int vertexSpeedCount =
        std::min(50, static_cast<int>(vertices.size()));
    for (int i = 0; i < vertexSpeedCount; ++i) {
        const int vertex = vertices[static_cast<std::size_t>(i)];
        const auto localStart = std::chrono::steady_clock::now();
        const VertexRepairSummary local = engine.repairVertex(vertex);
        const auto localEnd = std::chrono::steady_clock::now();
        const auto fullStart = std::chrono::steady_clock::now();
        const FullMstResult full =
            fullKruskalSkipVertex(dynamicGraph, vertex);
        const auto fullEnd = std::chrono::steady_clock::now();
        (void)local;
        (void)full;
        const double localUs =
            std::chrono::duration<double, std::micro>(localEnd - localStart).count();
        const double fullUs =
            std::chrono::duration<double, std::micro>(fullEnd - fullStart).count();
        localVertexTotalUs += localUs;
        fullVertexTotalUs += fullUs;
        dynamicCsv << "vertex," << vertex << ',' << localUs << ',' << fullUs
                   << '\n';
        ++vertexFailures;
    }

    std::cout << "\n=== 实验三：动态修复加速比 V=" << dynamicN
              << " E=" << dynamicM << " ===\n";
    std::cout << "edge failures: " << edgeFailures
              << ", local avg=" << (localEdgeTotalUs / edgeFailures)
              << "us, full avg=" << (fullEdgeTotalUs / edgeFailures)
              << "us, speedup=" << (fullEdgeTotalUs / localEdgeTotalUs) << "x\n";
    std::cout << "vertex failures: " << vertexFailures
              << ", local avg=" << (localVertexTotalUs / vertexFailures)
              << "us, full avg=" << (fullVertexTotalUs / vertexFailures)
              << "us, speedup=" << (fullVertexTotalUs / localVertexTotalUs)
              << "x\n";
    std::cout << "CSV files: benchmark_mst.csv, benchmark_dynamic.csv\n";
    return 0;
}
