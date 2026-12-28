#include "mst.hpp"

#include "union_find.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <functional>
#include <limits>
#include <queue>
#include <string>
#include <utility>

namespace mstlab {

namespace {

double elapsedMilliseconds(const std::chrono::steady_clock::time_point& start) {
    return std::chrono::duration<double, std::milli>(
               std::chrono::steady_clock::now() - start)
        .count();
}

AnimationEvent makeEvent(
    AnimationEventType type,
    int vertex,
    int other,
    int edgeId,
    long long weight,
    std::string message) {
    AnimationEvent event;
    event.type = type;
    event.vertex = vertex;
    event.other = other;
    event.edgeId = edgeId;
    event.weight = weight;
    event.message = std::move(message);
    return event;
}

}  // namespace

MSTResult PrimSolver::solve(const Graph& graph, bool recordEvents) const {
    const auto startTime = std::chrono::steady_clock::now();
    MSTResult result;
    const int n = graph.vertexCount();

    if (recordEvents) {
        result.events.push_back(makeEvent(
            AnimationEventType::AlgorithmStart, -1, -1, -1, 0,
            "Prim 开始：n=" + std::to_string(n) +
                "，m=" + std::to_string(graph.edgeCount())));
    }

    if (n == 0 || !graph.isConnected()) {
        result.connected = false;
        result.message = "Prim：图不连通（或为空），不存在最小生成树";
        if (recordEvents) {
            result.events.push_back(makeEvent(
                AnimationEventType::AlgorithmFinished, -1, -1, -1, 0,
                result.message));
        }
        result.elapsedMs = elapsedMilliseconds(startTime);
        return result;
    }

    constexpr long long INF = std::numeric_limits<long long>::max() / 4;
    std::vector<long long> distance(static_cast<std::size_t>(n), INF);
    std::vector<int> parentEdge(static_cast<std::size_t>(n), -1);
    std::vector<char> used(static_cast<std::size_t>(n), 0);

    distance[0] = 0;
    bool completed = true;

    for (int iteration = 0; iteration < n; ++iteration) {
        int u = -1;
        for (int v = 0; v < n; ++v) {
            if (!used[v] && (u == -1 || distance[v] < distance[u])) {
                u = v;
            }
        }

        if (u == -1 || distance[u] == INF) {
            completed = false;
            break;
        }

        used[u] = 1;
        if (parentEdge[u] != -1) {
            result.edgeIds.push_back(parentEdge[u]);
            result.totalWeight += distance[u];
        }

        if (recordEvents) {
            result.events.push_back(makeEvent(
                AnimationEventType::VertexSelected, u, -1, parentEdge[u],
                distance[u],
                "选点 " + std::to_string(u) +
                    (parentEdge[u] == -1
                         ? "（起点）"
                         : "，通过边 " + std::to_string(parentEdge[u]))));
        }

        for (const Graph::Adjacent& edge : graph.adjacency()[u]) {
            if (used[edge.to]) {
                continue;
            }

            if (recordEvents) {
                result.events.push_back(makeEvent(
                    AnimationEventType::EdgeConsidered, u, edge.to, edge.edgeId,
                    edge.weight,
                    "Prim 考察边 " + std::to_string(edge.edgeId) + "（" +
                        std::to_string(u) + " - " +
                        std::to_string(edge.to) + "）"));
            }

            if (edge.weight < distance[edge.to]) {
                distance[edge.to] = edge.weight;
                parentEdge[edge.to] = edge.edgeId;
                if (recordEvents) {
                    result.events.push_back(makeEvent(
                        AnimationEventType::KeyUpdated, edge.to, u, edge.edgeId,
                        edge.weight,
                        "更新顶点 " + std::to_string(edge.to) +
                            " 的最小连接权值为 " +
                            std::to_string(edge.weight)));
                }
            }
        }
    }

    if (!completed) {
        result.connected = false;
        result.totalWeight = 0;
        result.edgeIds.clear();
        result.message = "Prim：未能访问全部顶点，图不连通";
    } else {
        result.connected = true;
        result.message = "Prim：找到最小生成树，总权值 " +
                         std::to_string(result.totalWeight);
    }

    if (recordEvents) {
        result.events.push_back(makeEvent(
            AnimationEventType::AlgorithmFinished, -1, -1, -1,
            result.totalWeight, result.message));
    }
    result.elapsedMs = elapsedMilliseconds(startTime);
    return result;
}

MSTResult HeapPrimSolver::solve(const Graph& graph, bool recordEvents) const {
    const auto startTime = std::chrono::steady_clock::now();
    MSTResult result;
    const int n = graph.vertexCount();

    if (recordEvents) {
        result.events.push_back(makeEvent(
            AnimationEventType::AlgorithmStart, -1, -1, -1, 0,
            "HeapPrim 开始：n=" + std::to_string(n) +
                "，m=" + std::to_string(graph.edgeCount())));
    }

    if (n == 0 || !graph.isConnected()) {
        result.connected = false;
        result.message = "HeapPrim：图不连通（或为空），不存在最小生成树";
        if (recordEvents) {
            result.events.push_back(makeEvent(
                AnimationEventType::AlgorithmFinished, -1, -1, -1, 0,
                result.message));
        }
        result.elapsedMs = elapsedMilliseconds(startTime);
        return result;
    }

    constexpr long long INF = std::numeric_limits<long long>::max() / 4;
    std::vector<long long> distance(static_cast<std::size_t>(n), INF);
    std::vector<int> parentEdge(static_cast<std::size_t>(n), -1);
    std::vector<char> used(static_cast<std::size_t>(n), 0);

    using QueueEntry = std::pair<long long, int>;
    std::priority_queue<
        QueueEntry, std::vector<QueueEntry>, std::greater<QueueEntry>>
        queue;

    distance[0] = 0;
    queue.push({0, 0});
    int selectedCount = 0;

    while (!queue.empty() && selectedCount < n) {
        const auto [currentDistance, u] = queue.top();
        queue.pop();

        if (used[u] || currentDistance != distance[u]) {
            continue;
        }

        used[u] = 1;
        ++selectedCount;
        if (parentEdge[u] != -1) {
            result.edgeIds.push_back(parentEdge[u]);
            result.totalWeight += currentDistance;
        }

        if (recordEvents) {
            result.events.push_back(makeEvent(
                AnimationEventType::VertexSelected, u, -1, parentEdge[u],
                currentDistance,
                "堆优化 Prim 选点 " + std::to_string(u) +
                    (parentEdge[u] == -1
                         ? "（起点）"
                         : "，通过边 " + std::to_string(parentEdge[u]))));
        }

        for (const Graph::Adjacent& edge : graph.adjacency()[u]) {
            if (used[edge.to]) {
                continue;
            }

            if (recordEvents) {
                result.events.push_back(makeEvent(
                    AnimationEventType::EdgeConsidered, u, edge.to, edge.edgeId,
                    edge.weight,
                    "HeapPrim 考察边 " + std::to_string(edge.edgeId) + "（" +
                        std::to_string(u) + " - " +
                        std::to_string(edge.to) + "）"));
            }

            if (edge.weight < distance[edge.to]) {
                distance[edge.to] = edge.weight;
                parentEdge[edge.to] = edge.edgeId;
                queue.push({edge.weight, edge.to});
                if (recordEvents) {
                    result.events.push_back(makeEvent(
                        AnimationEventType::KeyUpdated, edge.to, u, edge.edgeId,
                        edge.weight,
                        "更新顶点 " + std::to_string(edge.to) +
                            " 的最小连接权值为 " +
                            std::to_string(edge.weight)));
                }
            }
        }
    }

    result.connected = selectedCount == n;
    if (!result.connected) {
        result.edgeIds.clear();
        result.totalWeight = 0;
        result.message = "HeapPrim：图不连通";
    } else {
        result.message = "HeapPrim：找到最小生成树，总权值 " +
                         std::to_string(result.totalWeight);
    }

    if (recordEvents) {
        result.events.push_back(makeEvent(
            AnimationEventType::AlgorithmFinished, -1, -1, -1,
            result.totalWeight, result.message));
    }
    result.elapsedMs = elapsedMilliseconds(startTime);
    return result;
}

MSTResult DensePrimSolver::solve(const Graph& graph, bool recordEvents) const {
    const auto startTime = std::chrono::steady_clock::now();
    MSTResult result;
    const int n = graph.vertexCount();

    if (recordEvents) {
        result.events.push_back(makeEvent(
            AnimationEventType::AlgorithmStart, -1, -1, -1, 0,
            "DensePrim 开始：n=" + std::to_string(n) +
                "，m=" + std::to_string(graph.edgeCount())));
    }

    if (n == 0 || !graph.isConnected()) {
        result.connected = false;
        result.message = "DensePrim：图不连通（或为空），不存在最小生成树";
        if (recordEvents) {
            result.events.push_back(makeEvent(
                AnimationEventType::AlgorithmFinished, -1, -1, -1, 0,
                result.message));
        }
        result.elapsedMs = elapsedMilliseconds(startTime);
        return result;
    }

    constexpr long long INF = std::numeric_limits<long long>::max() / 4;
    const std::size_t cells =
        static_cast<std::size_t>(n) * static_cast<std::size_t>(n);
    std::vector<long long> matrix(cells, INF);
    std::vector<int> matrixEdgeId(cells, -1);

    for (const Graph::Edge& edge : graph.edges()) {
        const std::size_t a =
            static_cast<std::size_t>(edge.u) * n + edge.v;
        const std::size_t b =
            static_cast<std::size_t>(edge.v) * n + edge.u;
        if (edge.weight < matrix[a]) {
            matrix[a] = edge.weight;
            matrix[b] = edge.weight;
            matrixEdgeId[a] = edge.id;
            matrixEdgeId[b] = edge.id;
        }
    }

    std::vector<long long> distance(static_cast<std::size_t>(n), INF);
    std::vector<int> parentEdge(static_cast<std::size_t>(n), -1);
    std::vector<char> used(static_cast<std::size_t>(n), 0);
    distance[0] = 0;

    bool completed = true;
    for (int iteration = 0; iteration < n; ++iteration) {
        int u = -1;
        for (int v = 0; v < n; ++v) {
            if (!used[v] && (u == -1 || distance[v] < distance[u])) {
                u = v;
            }
        }
        if (u == -1 || distance[u] == INF) {
            completed = false;
            break;
        }

        used[u] = 1;
        if (parentEdge[u] != -1) {
            result.edgeIds.push_back(parentEdge[u]);
            result.totalWeight += distance[u];
        }
        if (recordEvents) {
            result.events.push_back(makeEvent(
                AnimationEventType::VertexSelected, u, -1, parentEdge[u],
                distance[u],
                "DensePrim 选点 " + std::to_string(u) +
                    (parentEdge[u] == -1
                         ? "（起点）"
                         : "，通过边 " + std::to_string(parentEdge[u]))));
        }

        const std::size_t row =
            static_cast<std::size_t>(u) * static_cast<std::size_t>(n);
        for (int v = 0; v < n; ++v) {
            if (used[v]) {
                continue;
            }
            const long long weight =
                matrix[row + static_cast<std::size_t>(v)];
            if (weight == INF) {
                continue;
            }
            if (recordEvents) {
                result.events.push_back(makeEvent(
                    AnimationEventType::EdgeConsidered, u, v,
                    matrixEdgeId[row + static_cast<std::size_t>(v)], weight,
                    "DensePrim 考察边 " +
                        std::to_string(
                            matrixEdgeId[row + static_cast<std::size_t>(v)]) +
                        "（" + std::to_string(u) + " - " +
                        std::to_string(v) + "）"));
            }
            if (weight < distance[v]) {
                distance[v] = weight;
                parentEdge[v] =
                    matrixEdgeId[row + static_cast<std::size_t>(v)];
                if (recordEvents) {
                    result.events.push_back(makeEvent(
                        AnimationEventType::KeyUpdated, v, u, parentEdge[v],
                        weight,
                        "更新顶点 " + std::to_string(v) +
                            " 的最小连接权值为 " + std::to_string(weight)));
                }
            }
        }
    }

    result.connected = completed;
    if (!completed) {
        result.edgeIds.clear();
        result.totalWeight = 0;
        result.message = "DensePrim：图不连通";
    } else {
        result.message = "DensePrim：找到最小生成树，总权值 " +
                         std::to_string(result.totalWeight);
    }

    if (recordEvents) {
        result.events.push_back(makeEvent(
            AnimationEventType::AlgorithmFinished, -1, -1, -1,
            result.totalWeight, result.message));
    }
    result.elapsedMs = elapsedMilliseconds(startTime);
    return result;
}

MSTResult KruskalSolver::solve(const Graph& graph, bool recordEvents) const {
    const auto startTime = std::chrono::steady_clock::now();
    MSTResult result;
    const int n = graph.vertexCount();

    if (recordEvents) {
        result.events.push_back(makeEvent(
            AnimationEventType::AlgorithmStart, -1, -1, -1, 0,
            "Kruskal 开始：n=" + std::to_string(n) +
                "，m=" + std::to_string(graph.edgeCount())));
    }

    if (n == 0 || !graph.isConnected()) {
        result.connected = false;
        result.message = "Kruskal：图不连通（或为空），不存在最小生成树";
        if (recordEvents) {
            result.events.push_back(makeEvent(
                AnimationEventType::AlgorithmFinished, -1, -1, -1, 0,
                result.message));
        }
        result.elapsedMs = elapsedMilliseconds(startTime);
        return result;
    }

    std::vector<Graph::Edge> sortedEdges = graph.edges();
    std::sort(
        sortedEdges.begin(), sortedEdges.end(),
        [](const Graph::Edge& a, const Graph::Edge& b) {
            if (a.weight != b.weight) {
                return a.weight < b.weight;
            }
            return a.id < b.id;
        });

    UnionFind uf(n);
    for (const Graph::Edge& edge : sortedEdges) {
        if (recordEvents) {
            result.events.push_back(makeEvent(
                AnimationEventType::EdgeConsidered, edge.u, edge.v, edge.id,
                edge.weight,
                "Kruskal 考察边 " + std::to_string(edge.id) + "（" +
                    std::to_string(edge.u) + " - " +
                    std::to_string(edge.v) + "，w=" +
                    std::to_string(edge.weight) + "）"));
        }

        if (uf.unite(edge.u, edge.v)) {
            result.edgeIds.push_back(edge.id);
            result.totalWeight += edge.weight;
            if (recordEvents) {
                result.events.push_back(makeEvent(
                    AnimationEventType::EdgeAccepted, edge.u, edge.v, edge.id,
                    edge.weight,
                    "接受边 " + std::to_string(edge.id) +
                        "，并查集合并 " + std::to_string(edge.u) + " 与 " +
                        std::to_string(edge.v)));
                result.events.push_back(makeEvent(
                    AnimationEventType::Union, edge.u, edge.v, edge.id,
                    edge.weight,
                    "并查集合并操作：" + std::to_string(edge.u) + " - " +
                        std::to_string(edge.v)));
            }

            if (static_cast<int>(result.edgeIds.size()) == n - 1) {
                break;
            }
        } else if (recordEvents) {
            result.events.push_back(makeEvent(
                AnimationEventType::EdgeRejected, edge.u, edge.v, edge.id,
                edge.weight,
                "拒绝边 " + std::to_string(edge.id) + "：两端已连通，会形成环"));
        }
    }

    result.connected = true;
    result.message = "Kruskal：找到最小生成树，总权值 " +
                     std::to_string(result.totalWeight);

    if (recordEvents) {
        result.events.push_back(makeEvent(
            AnimationEventType::AlgorithmFinished, -1, -1, -1,
            result.totalWeight, result.message));
    }
    result.elapsedMs = elapsedMilliseconds(startTime);
    return result;
}

}  // namespace mstlab
