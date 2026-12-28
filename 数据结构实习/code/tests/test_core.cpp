#include "animation_playback.hpp"
#include "graph.hpp"
#include "graph_generator.hpp"
#include "graph_io.hpp"
#include "mst.hpp"
#include "reliability.hpp"
#include "second_mst.hpp"
#include "union_find.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <functional>
#include <iostream>
#include <limits>
#include <random>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace mstlab;

namespace {

int failures = 0;

#define CHECK(condition)                                                        \
    do {                                                                        \
        if (!(condition)) {                                                     \
            std::cerr << "FAILED " << __FILE__ << ":" << __LINE__ << ": "      \
                      << #condition << "\n";                                    \
            ++failures;                                                         \
        }                                                                       \
    } while (false)

Graph makeBridgeGraph() {
    Graph graph(6);
    graph.addEdge(0, 1, 4);  // id 0
    graph.addEdge(1, 2, 1);  // id 1
    graph.addEdge(2, 0, 3);  // id 2
    graph.addEdge(2, 3, 2);  // id 3, bridge
    graph.addEdge(3, 4, 5);  // id 4
    graph.addEdge(4, 5, 2);  // id 5
    graph.addEdge(5, 3, 7);  // id 6
    return graph;
}

Graph makeRandomConnectedGraph(int n, unsigned seed) {
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> weightDistribution(1, 20);
    Graph graph(n);
    std::set<std::pair<int, int>> used;

    auto addUnique = [&](int u, int v) {
        if (u == v) {
            return false;
        }
        const int a = std::min(u, v);
        const int b = std::max(u, v);
        if (used.find({a, b}) != used.end()) {
            return false;
        }
        used.insert({a, b});
        graph.addEdge(a, b, weightDistribution(rng));
        return true;
    };

    for (int v = 1; v < n; ++v) {
        const int u = static_cast<int>(rng() % static_cast<unsigned>(v));
        addUnique(u, v);
    }

    const int maxExtra = n * (n - 1) / 2 - (n - 1);
    const int extra = std::min(maxExtra, static_cast<int>(rng() % 6));
    int attempts = 0;
    int added = 0;
    while (added < extra && attempts < 10000) {
        ++attempts;
        const int u = static_cast<int>(rng() % static_cast<unsigned>(n));
        const int v = static_cast<int>(rng() % static_cast<unsigned>(n));
        if (addUnique(u, v)) {
            ++added;
        }
    }
    return graph;
}

long long bruteForceMST(const Graph& graph) {
    const int n = graph.vertexCount();
    if (n <= 1) {
        return 0;
    }
    const std::vector<Graph::Edge>& edges = graph.edges();
    const int m = static_cast<int>(edges.size());
    long long best = std::numeric_limits<long long>::max();
    std::vector<int> chosen;

    std::function<void(int, int)> search = [&](int start, int need) {
        if (need == 0) {
            UnionFind uf(n);
            long long total = 0;
            for (int index : chosen) {
                const Graph::Edge& edge = edges[index];
                if (!uf.unite(edge.u, edge.v)) {
                    return;
                }
                total += edge.weight;
            }
            if (uf.componentCount() == 1) {
                best = std::min(best, total);
            }
            return;
        }
        for (int i = start; i + need <= m; ++i) {
            chosen.push_back(i);
            search(i + 1, need - 1);
            chosen.pop_back();
        }
    };
    search(0, n - 1);
    return best;
}

std::vector<long long> bruteForceAllTreeWeights(const Graph& graph) {
    const int n = graph.vertexCount();
    const std::vector<Graph::Edge>& edges = graph.edges();
    const int m = static_cast<int>(edges.size());
    std::vector<long long> weights;
    std::vector<int> chosen;

    if (n <= 1) {
        weights.push_back(0);
        return weights;
    }

    std::function<void(int, int)> search = [&](int start, int need) {
        if (need == 0) {
            UnionFind uf(n);
            long long total = 0;
            for (int index : chosen) {
                const Graph::Edge& edge = edges[index];
                if (!uf.unite(edge.u, edge.v)) {
                    return;
                }
                total += edge.weight;
            }
            if (uf.componentCount() == 1) {
                weights.push_back(total);
            }
            return;
        }
        for (int i = start; i + need <= m; ++i) {
            chosen.push_back(i);
            search(i + 1, need - 1);
            chosen.pop_back();
        }
    };
    search(0, n - 1);
    std::sort(weights.begin(), weights.end());
    return weights;
}

void testGraphBasics() {
    const Graph graph = makeBridgeGraph();
    CHECK(graph.vertexCount() == 6);
    CHECK(graph.edgeCount() == 7);
    CHECK(graph.isConnected());

    const auto components = graph.connectedComponents();
    CHECK(components.size() == 6);
    for (int component : components) {
        CHECK(component == 0);
    }

    Graph without = graph;
    CHECK(without.removeEdge(3));
    CHECK(!without.removeEdge(3));
    CHECK(without.edgeCount() == 6);
    CHECK(!without.isConnected());

    const Graph reduced = graph.withoutVertex(2);
    CHECK(reduced.vertexCount() == 5);
    CHECK(reduced.edgeCount() == 4);
    CHECK(!reduced.isConnected());

    bool selfLoopRejected = false;
    try {
        Graph bad(2);
        bad.addEdge(0, 0, 1);
    } catch (const std::invalid_argument&) {
        selfLoopRejected = true;
    }
    CHECK(selfLoopRejected);

    Graph disconnected(4);
    disconnected.addEdge(0, 1, 1);
    disconnected.addEdge(2, 3, 1);
    CHECK(!disconnected.isConnected());
    const auto disconnectedComponents = disconnected.connectedComponents();
    CHECK(disconnectedComponents.size() == 4);
    CHECK(disconnectedComponents[0] == disconnectedComponents[1]);
    CHECK(disconnectedComponents[2] == disconnectedComponents[3]);
    CHECK(disconnectedComponents[0] != disconnectedComponents[2]);

    Graph empty(0);
    CHECK(!empty.isConnected());
}

void testMST() {
    const Graph graph = makeBridgeGraph();
    const PrimSolver prim;
    const HeapPrimSolver heapPrim;
    const DensePrimSolver densePrim;
    const KruskalSolver kruskal;

    const MSTResult primResult = prim.solve(graph, true);
    const MSTResult heapResult = heapPrim.solve(graph, false);
    const MSTResult denseResult = densePrim.solve(graph, false);
    const MSTResult kruskalResult = kruskal.solve(graph, false);

    CHECK(primResult.connected);
    CHECK(heapResult.connected);
    CHECK(denseResult.connected);
    CHECK(kruskalResult.connected);
    CHECK(primResult.totalWeight == 13);
    CHECK(heapResult.totalWeight == 13);
    CHECK(denseResult.totalWeight == 13);
    CHECK(kruskalResult.totalWeight == 13);
    CHECK(primResult.edgeIds.size() == 5);
    CHECK(kruskalResult.edgeIds.size() == 5);
    CHECK(primResult.elapsedMs >= 0.0);
    CHECK(kruskalResult.elapsedMs >= 0.0);
    CHECK(!primResult.events.empty());
    CHECK(kruskalResult.events.empty());

    const MSTResult kruskalEvents = kruskal.solve(graph, true);
    bool hasAccepted = false;
    bool hasRejected = false;
    for (const AnimationEvent& event : kruskalEvents.events) {
        hasAccepted = hasAccepted ||
                      event.type == AnimationEventType::EdgeAccepted;
        hasRejected = hasRejected ||
                      event.type == AnimationEventType::EdgeRejected;
    }
    CHECK(hasAccepted);
    CHECK(hasRejected);

    Graph disconnected(4);
    disconnected.addEdge(0, 1, 1);
    disconnected.addEdge(2, 3, 1);
    CHECK(!prim.solve(disconnected, false).connected);
    CHECK(!heapPrim.solve(disconnected, false).connected);
    CHECK(!densePrim.solve(disconnected, false).connected);
    CHECK(!kruskal.solve(disconnected, false).connected);

    Graph empty(0);
    CHECK(!prim.solve(empty, false).connected);
    CHECK(!heapPrim.solve(empty, false).connected);
    CHECK(!densePrim.solve(empty, false).connected);
    CHECK(!kruskal.solve(empty, false).connected);
}

void testSecondMST() {
    const Graph graph = makeBridgeGraph();
    const KruskalSolver kruskal;
    const MSTResult mst = kruskal.solve(graph, false);
    const SecondMSTSolver solver;

    const SecondMSTResult strict = solver.solve(graph, mst, true);
    const SecondMSTResult nonStrict = solver.solve(graph, mst, false);
    CHECK(strict.exists);
    CHECK(strict.totalWeight == 14);
    CHECK(nonStrict.exists);
    CHECK(nonStrict.totalWeight == 14);

    // 全为 1 的三角形：MST 权值为 2，但不存在严格次小。
    Graph triangle(3);
    triangle.addEdge(0, 1, 1);
    triangle.addEdge(1, 2, 1);
    triangle.addEdge(2, 0, 1);
    const MSTResult triangleMst = kruskal.solve(triangle, false);
    CHECK(triangleMst.totalWeight == 2);
    CHECK(!solver.solve(triangle, triangleMst, true).exists);
    CHECK(solver.solve(triangle, triangleMst, false).exists);
    CHECK(solver.solve(triangle, triangleMst, false).totalWeight == 2);

    // 四边为 1、对角线为 2：非严格次小 = MST，严格次小 = MST + 1。
    Graph square(4);
    square.addEdge(0, 1, 1);
    square.addEdge(1, 2, 1);
    square.addEdge(2, 3, 1);
    square.addEdge(3, 0, 1);
    square.addEdge(0, 2, 2);
    const MSTResult squareMst = kruskal.solve(square, false);
    CHECK(squareMst.totalWeight == 3);
    const SecondMSTResult squareStrict = solver.solve(square, squareMst, true);
    const SecondMSTResult squareNonStrict = solver.solve(square, squareMst, false);
    CHECK(squareNonStrict.exists);
    CHECK(squareNonStrict.totalWeight == 3);
    CHECK(squareStrict.exists);
    CHECK(squareStrict.totalWeight == 4);

    // 两顶点一条边：不存在次小生成树。
    Graph line(2);
    line.addEdge(0, 1, 5);
    const MSTResult lineMst = kruskal.solve(line, false);
    CHECK(!solver.solve(line, lineMst, true).exists);
    CHECK(!solver.solve(line, lineMst, false).exists);
}

void testPlayback() {
    const Graph graph = makeBridgeGraph();
    const PrimSolver prim;
    const KruskalSolver kruskal;

    const MSTResult primResult = prim.solve(graph, true);
    AnimationPlayback playback;
    playback.setEvents(primResult.events);
    while (!playback.finished()) {
        CHECK(playback.step());
    }
    std::vector<int> accepted = playback.state().acceptedEdges;
    std::vector<int> expected = primResult.edgeIds;
    std::sort(accepted.begin(), accepted.end());
    std::sort(expected.begin(), expected.end());
    CHECK(accepted == expected);
    CHECK(playback.state().selectedVertices.size() == 6);
    CHECK(playback.eventIndex() == playback.eventCount());

    const MSTResult kruskalResult = kruskal.solve(graph, true);
    playback.setEvents(kruskalResult.events);
    while (playback.step()) {
    }
    accepted = playback.state().acceptedEdges;
    expected = kruskalResult.edgeIds;
    std::sort(accepted.begin(), accepted.end());
    std::sort(expected.begin(), expected.end());
    CHECK(accepted == expected);
    CHECK(playback.state().selectedVertices.empty());

    playback.reset();
    CHECK(playback.finished() == false);
    CHECK(playback.eventIndex() == 0);
    CHECK(playback.state().acceptedEdges.empty());
}

void testGeneratorAndIO() {
    for (int trial = 0; trial < 20; ++trial) {
        const int n = 4 + trial % 6;
        const int maxEdges = n * (n - 1) / 2;
        const int m = (n - 1) + (trial * 3) % (maxEdges - (n - 1) + 1);
        const Graph graph = generateRandomConnectedGraph(
            n, m, static_cast<unsigned>(500 + trial), 1, 50);
        CHECK(graph.vertexCount() == n);
        CHECK(graph.edgeCount() == m);
        CHECK(graph.isConnected());
        CHECK(graph.hasVertexPositions());

        std::set<std::pair<int, int>> pairs;
        for (const Graph::Edge& edge : graph.edges()) {
            pairs.insert({std::min(edge.u, edge.v), std::max(edge.u, edge.v)});
        }
        CHECK(static_cast<int>(pairs.size()) == m);
    }

    const Graph generated =
        generateRandomConnectedGraph(6, 15, 12345, 1, 20);
    CHECK(generated.edgeCount() == 15);
    CHECK(generated.isConnected());
    CHECK(generated.hasVertexPositions());

    const std::string text = serializeGraphText(generated);
    Graph parsed;
    std::string error;
    CHECK(parseGraphText(text, parsed, &error));
    CHECK(parsed.vertexCount() == generated.vertexCount());
    CHECK(parsed.edgeCount() == generated.edgeCount());
    CHECK(parsed.hasVertexPositions());
    for (int i = 0; i < parsed.vertexCount(); ++i) {
        CHECK(std::abs(parsed.vertexPositions()[i].x -
                       generated.vertexPositions()[i].x) < 1e-6);
        CHECK(std::abs(parsed.vertexPositions()[i].y -
                       generated.vertexPositions()[i].y) < 1e-6);
    }
    for (int i = 0; i < generated.edgeCount(); ++i) {
        CHECK(parsed.edges()[i].u == generated.edges()[i].u);
        CHECK(parsed.edges()[i].v == generated.edges()[i].v);
        CHECK(parsed.edges()[i].weight == generated.edges()[i].weight);
    }

    const std::string commented =
        "# a graph\n4 3\n0 1 4 # edge\n1 2 3\n2 3 2\n";
    Graph withComments;
    CHECK(parseGraphText(commented, withComments, &error));
    CHECK(withComments.vertexCount() == 4);
    CHECK(withComments.edgeCount() == 3);
    CHECK(withComments.isConnected());

    Graph invalid;
    CHECK(!parseGraphText("4 3\n0 1 2\n", invalid, &error));
    CHECK(!error.empty());
    error.clear();
    CHECK(!parseGraphText("2 1\n0 0 1\n", invalid, &error));
    CHECK(!error.empty());

    const std::string temporaryPath = "mst_graph_io_test.txt";
    CHECK(saveGraphToTextFile(temporaryPath, generated, &error));
    Graph fromFile;
    CHECK(loadGraphFromTextFile(temporaryPath, fromFile, &error));
    CHECK(fromFile.edgeCount() == generated.edgeCount());
    std::remove(temporaryPath.c_str());
}

void testReliability() {
    const Graph graph = makeBridgeGraph();
    const KruskalSolver kruskal;
    const MSTResult mst = kruskal.solve(graph, false);
    const ReliabilityAnalyzer analyzer;

    const std::vector<int> bridges = analyzer.findBridges(graph);
    CHECK(bridges.size() == 1);
    CHECK(!bridges.empty() && bridges[0] == 3);

    const RedundancyInfo info = analyzer.analyzeRedundancy(graph, mst);
    CHECK(info.vertexCount == 6);
    CHECK(info.edgeCount == 7);
    CHECK(info.componentCount == 1);
    CHECK(info.forestEdgeCount == 5);
    CHECK(info.cycleRank == 2);
    CHECK(info.nonTreeEdgeCount == 2);
    CHECK(info.bridgeCount == 1);
    CHECK(std::abs(info.nonTreeEdgeRatio - 2.0 / 7.0) < 1e-12);
    CHECK(std::abs(info.edgeRedundancyRatePercent - 2.0 / 7.0 * 100.0) <
          1e-9);
    CHECK(std::abs(info.bridgeRatioPercent - 20.0) < 1e-9);
    CHECK(info.cutVertexCount == 2);
    CHECK((info.cutVertexIds == std::vector<int>{2, 3}));
    CHECK(info.recoveryEdgeCount == 4);
    CHECK(std::abs(info.averageRecoveryIncrement - 2.75) < 1e-9);
    CHECK(info.strictSecondMstExists);
    CHECK(info.nonStrictSecondMstExists);
    CHECK(std::abs(info.strictSecondMstMarginPercent -
                   (1.0 / 13.0 * 100.0)) < 1e-9);
    CHECK(std::abs(info.nonStrictSecondMstMarginPercent -
                   (1.0 / 13.0 * 100.0)) < 1e-9);

    const EdgeFailureResult treeEdgeFailure = analyzer.analyzeEdgeFailure(graph, 1, mst);
    CHECK(treeEdgeFailure.connectedAfterFailure);
    CHECK(treeEdgeFailure.mstChanged);
    CHECK(treeEdgeFailure.replacementEdgeId == 0);
    CHECK(treeEdgeFailure.totalWeight == 16);
    CHECK(treeEdgeFailure.mstEdgeIds.size() == 5);

    const EdgeFailureResult nonTreeEdgeFailure = analyzer.analyzeEdgeFailure(graph, 0, mst);
    CHECK(nonTreeEdgeFailure.connectedAfterFailure);
    CHECK(!nonTreeEdgeFailure.mstChanged);
    CHECK(nonTreeEdgeFailure.totalWeight == 13);
    CHECK(nonTreeEdgeFailure.mstEdgeIds == mst.edgeIds);

    const EdgeFailureResult bridgeFailure = analyzer.analyzeEdgeFailure(graph, 3, mst);
    CHECK(!bridgeFailure.connectedAfterFailure);
    CHECK(!bridgeFailure.mstChanged);

    const EdgeFailureResult missingEdgeFailure =
        analyzer.analyzeEdgeFailure(graph, 999, mst);
    CHECK(!missingEdgeFailure.connectedAfterFailure);
    CHECK(!missingEdgeFailure.message.empty());

    const VertexFailureResult removed2 =
        analyzer.analyzeVertexFailure(graph, 2, mst);
    CHECK(!removed2.connectedAfterFailure);
    CHECK(!removed2.mstExists);
    CHECK(removed2.remainingGraph.vertexCount() == 5);
    CHECK(removed2.componentIds.size() == 5);
    CHECK(removed2.componentIds[0] == removed2.componentIds[1]);
    CHECK(removed2.componentIds[2] == removed2.componentIds[3]);
    CHECK(removed2.componentIds[3] == removed2.componentIds[4]);
    CHECK(removed2.componentIds[1] != removed2.componentIds[2]);
    CHECK(removed2.newToOldVertex == std::vector<int>({0, 1, 3, 4, 5}));
    CHECK(removed2.oldToNewVertex == std::vector<int>({0, 1, -1, 2, 3, 4}));

    const VertexFailureResult removed4 =
        analyzer.analyzeVertexFailure(graph, 4, mst);
    CHECK(removed4.connectedAfterFailure);
    CHECK(removed4.mstExists);
    CHECK(removed4.mst.totalWeight == 13);
    CHECK(removed4.mst.edgeIds.size() == 4);
    CHECK(removed4.newToOldVertex == std::vector<int>({0, 1, 2, 3, 5}));

    // 两顶点一条边：删除一个顶点后剩单个顶点，应仍为连通且 MST 权值为 0。
    Graph line(2);
    line.addEdge(0, 1, 5);
    const MSTResult lineMst = kruskal.solve(line, false);
    const VertexFailureResult lineRemoved =
        analyzer.analyzeVertexFailure(line, 0, lineMst);
    CHECK(lineRemoved.connectedAfterFailure);
    CHECK(lineRemoved.mstExists);
    CHECK(lineRemoved.mst.totalWeight == 0);
    CHECK(lineRemoved.mst.edgeIds.empty());

    // 单个顶点删除后没有剩余顶点，不能构成生成树。
    Graph single(1);
    const MSTResult singleMst = kruskal.solve(single, false);
    const VertexFailureResult singleRemoved =
        analyzer.analyzeVertexFailure(single, 0, singleMst);
    CHECK(!singleRemoved.connectedAfterFailure);
    CHECK(!singleRemoved.mstExists);
}

void testRandomGraphs() {
    const PrimSolver prim;
    const HeapPrimSolver heapPrim;
    const DensePrimSolver densePrim;
    const KruskalSolver kruskal;
    const SecondMSTSolver secondMstSolver;
    const ReliabilityAnalyzer analyzer;

    for (int trial = 0; trial < 40; ++trial) {
        const int n = 4 + trial % 3;  // 4, 5, 6
        const Graph graph =
            makeRandomConnectedGraph(n, static_cast<unsigned>(1000 + trial));
        const MSTResult primResult = prim.solve(graph, false);
        const MSTResult heapResult = heapPrim.solve(graph, false);
        const MSTResult denseResult = densePrim.solve(graph, false);
        const MSTResult kruskalResult = kruskal.solve(graph, false);

        CHECK(primResult.connected);
        CHECK(heapResult.connected);
        CHECK(denseResult.connected);
        CHECK(kruskalResult.connected);
        CHECK(primResult.totalWeight == kruskalResult.totalWeight);
        CHECK(heapResult.totalWeight == kruskalResult.totalWeight);
        CHECK(denseResult.totalWeight == kruskalResult.totalWeight);
        CHECK(primResult.edgeIds.size() == static_cast<std::size_t>(n - 1));
        CHECK(kruskalResult.edgeIds.size() == static_cast<std::size_t>(n - 1));

        const long long bruteMst = bruteForceMST(graph);
        CHECK(bruteMst == kruskalResult.totalWeight);

        const std::vector<long long> treeWeights = bruteForceAllTreeWeights(graph);
        CHECK(!treeWeights.empty());
        CHECK(treeWeights[0] == kruskalResult.totalWeight);

        bool expectedStrictExists = false;
        long long expectedStrict = 0;
        for (std::size_t i = 1; i < treeWeights.size(); ++i) {
            if (treeWeights[i] > treeWeights[0]) {
                expectedStrictExists = true;
                expectedStrict = treeWeights[i];
                break;
            }
        }
        const bool expectedNonStrictExists = treeWeights.size() >= 2;
        const long long expectedNonStrict =
            expectedNonStrictExists ? treeWeights[1] : 0;

        const SecondMSTResult strict =
            secondMstSolver.solve(graph, kruskalResult, true);
        const SecondMSTResult nonStrict =
            secondMstSolver.solve(graph, kruskalResult, false);
        CHECK(strict.exists == expectedStrictExists);
        if (expectedStrictExists) {
            CHECK(strict.totalWeight == expectedStrict);
        }
        CHECK(nonStrict.exists == expectedNonStrictExists);
        if (expectedNonStrictExists) {
            CHECK(nonStrict.totalWeight == expectedNonStrict);
        }

        const std::vector<int> bridges = analyzer.findBridges(graph);
        std::vector<int> naiveBridges;
        for (const Graph::Edge& edge : graph.edges()) {
            Graph without = graph;
            without.removeEdge(edge.id);
            if (!without.isConnected()) {
                naiveBridges.push_back(edge.id);
            }
        }
        std::sort(naiveBridges.begin(), naiveBridges.end());
        CHECK(bridges == naiveBridges);

        const std::vector<int> cutVertices = analyzer.findCutVertices(graph);
        std::vector<int> naiveCutVertices;
        for (int vertex = 0; vertex < n; ++vertex) {
            const Graph reduced = graph.withoutVertex(vertex);
            if (!reduced.isConnected()) {
                naiveCutVertices.push_back(vertex);
            }
        }
        CHECK(cutVertices == naiveCutVertices);

        for (const Graph::Edge& edge : graph.edges()) {
            Graph without = graph;
            without.removeEdge(edge.id);
            const bool expectedConnected = without.isConnected();
            const EdgeFailureResult failure =
                analyzer.analyzeEdgeFailure(graph, edge.id, kruskalResult);
            CHECK(failure.connectedAfterFailure == expectedConnected);
            if (expectedConnected) {
                const MSTResult recomputed = kruskal.solve(without, false);
                CHECK(failure.totalWeight == recomputed.totalWeight);
            }
        }

        for (int vertex = 0; vertex < n; ++vertex) {
            const Graph reduced = graph.withoutVertex(vertex);
            const bool expectedConnected = reduced.isConnected();
            const VertexFailureResult failure =
                analyzer.analyzeVertexFailure(graph, vertex, kruskalResult);
            CHECK(failure.connectedAfterFailure == expectedConnected);
            if (expectedConnected) {
                const MSTResult recomputed = kruskal.solve(reduced, false);
                CHECK(failure.mst.totalWeight == recomputed.totalWeight);
                CHECK(failure.mst.edgeIds.size() ==
                      static_cast<std::size_t>(n - 2));
            }
        }
    }
}

}  // namespace

int main() {
    testGraphBasics();
    testMST();
    testSecondMST();
    testPlayback();
    testGeneratorAndIO();
    testReliability();
    testRandomGraphs();

    if (failures == 0) {
        std::cout << "All core tests passed.\n";
        return 0;
    }
    std::cerr << failures << " test check(s) failed.\n";
    return 1;
}
