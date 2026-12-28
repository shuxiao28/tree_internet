#include "graph_generator.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <random>
#include <stdexcept>
#include <unordered_set>
#include <utility>
#include <vector>

namespace mstlab {

namespace {

std::uint64_t edgeKey(int u, int v) {
    if (u > v) {
        std::swap(u, v);
    }
    return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(u)) << 32) |
           static_cast<std::uint32_t>(v);
}

}  // namespace

Graph generateRandomConnectedGraph(
    int n,
    int m,
    unsigned seed,
    long long minWeight,
    long long maxWeight) {
    if (n < 1) {
        throw std::invalid_argument(
            "generateRandomConnectedGraph: n must be at least 1");
    }
    if (minWeight > maxWeight) {
        throw std::invalid_argument(
            "generateRandomConnectedGraph: minWeight must be <= maxWeight");
    }

    const long long maxEdges = 1LL * n * (n - 1) / 2;
    if (m < n - 1 || static_cast<long long>(m) > maxEdges) {
        throw std::invalid_argument(
            "generateRandomConnectedGraph: edge count out of range");
    }

    std::mt19937 rng(seed);
    std::uniform_int_distribution<long long> weightDistribution(
        minWeight, maxWeight);
    Graph graph(n);

    // 小规模拓扑带二维坐标，用于界面布局；大规模压测不生成坐标以节省时间。
    if (n <= 30) {
        std::mt19937 positionRng(seed ^ 0x9e3779b9u);
        std::uniform_real_distribution<double> xDistribution(50.0, 750.0);
        std::uniform_real_distribution<double> yDistribution(50.0, 550.0);
        std::vector<std::pair<double, double>> points;
        points.reserve(static_cast<std::size_t>(n));
        for (int i = 0; i < n; ++i) {
            double x = xDistribution(positionRng);
            double y = yDistribution(positionRng);
            for (int attempt = 0; attempt < 400; ++attempt) {
                bool tooClose = false;
                for (const auto& point : points) {
                    const double dx = point.first - x;
                    const double dy = point.second - y;
                    if (dx * dx + dy * dy < 35.0 * 35.0) {
                        tooClose = true;
                        break;
                    }
                }
                if (!tooClose) {
                    break;
                }
                x = xDistribution(positionRng);
                y = yDistribution(positionRng);
            }
            points.emplace_back(x, y);
            graph.setVertexPosition(i, x, y);
        }
    }

    std::unordered_set<std::uint64_t> used;

    for (int v = 1; v < n; ++v) {
        const int u =
            static_cast<int>(rng() % static_cast<unsigned int>(v));
        used.insert(edgeKey(u, v));
        graph.addEdge(u, v, weightDistribution(rng));
    }

    int needed = m - (n - 1);
    if (needed == 0) {
        return graph;
    }

    const long long available = maxEdges - (n - 1);
    std::size_t attempts = 0;
    const std::size_t maxAttempts =
        static_cast<std::size_t>(needed) * 8 + 10000;

    // 稀疏图用随机尝试即可；稠密图接近满图时随机碰撞会变多，
    // 随机尝试失败后改为枚举剩余边。
    while (needed > 0 && attempts < maxAttempts) {
        ++attempts;
        const int u =
            static_cast<int>(rng() % static_cast<unsigned int>(n));
        const int v =
            static_cast<int>(rng() % static_cast<unsigned int>(n));
        if (u == v) {
            continue;
        }
        const std::uint64_t key = edgeKey(u, v);
        if (used.insert(key).second) {
            const int a = std::min(u, v);
            const int b = std::max(u, v);
            graph.addEdge(a, b, weightDistribution(rng));
            --needed;
        }
    }

    if (needed > 0) {
        std::vector<std::pair<int, int>> missing;
        if (available <= 2000000) {
            missing.reserve(static_cast<std::size_t>(needed));
            for (int u = 0; u < n; ++u) {
                for (int v = u + 1; v < n; ++v) {
                    if (used.find(edgeKey(u, v)) == used.end()) {
                        missing.emplace_back(u, v);
                    }
                }
            }
            std::shuffle(missing.begin(), missing.end(), rng);
            if (static_cast<int>(missing.size()) < needed) {
                throw std::logic_error(
                    "generateRandomConnectedGraph: unable to add enough edges");
            }
            for (int i = 0; i < needed; ++i) {
                const auto [u, v] = missing[static_cast<std::size_t>(i)];
                graph.addEdge(u, v, weightDistribution(rng));
            }
        } else {
            throw std::logic_error(
                "generateRandomConnectedGraph: dense fallback graph too large");
        }
    }

    return graph;
}

}  // namespace mstlab
