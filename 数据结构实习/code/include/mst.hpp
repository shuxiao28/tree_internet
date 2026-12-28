#pragma once

#include "animation.hpp"
#include "graph.hpp"

#include <string>
#include <vector>

namespace mstlab {

struct MSTResult {
    bool connected = false;
    long long totalWeight = 0;
    std::vector<int> edgeIds;
    double elapsedMs = 0.0;
    std::vector<AnimationEvent> events;
    std::string message;
};

class MSTSolver {
public:
    virtual ~MSTSolver() = default;
    virtual std::string name() const = 0;
    virtual MSTResult solve(const Graph& graph, bool recordEvents = false) const = 0;
};

class PrimSolver final : public MSTSolver {
public:
    std::string name() const override { return "Prim"; }
    MSTResult solve(const Graph& graph, bool recordEvents = false) const override;
};

class HeapPrimSolver final : public MSTSolver {
public:
    std::string name() const override { return "HeapPrim"; }
    MSTResult solve(const Graph& graph, bool recordEvents = false) const override;
};

class DensePrimSolver final : public MSTSolver {
public:
    std::string name() const override { return "DensePrim"; }
    MSTResult solve(const Graph& graph, bool recordEvents = false) const override;
};

class KruskalSolver final : public MSTSolver {
public:
    std::string name() const override { return "Kruskal"; }
    MSTResult solve(const Graph& graph, bool recordEvents = false) const override;
};

}  // namespace mstlab
