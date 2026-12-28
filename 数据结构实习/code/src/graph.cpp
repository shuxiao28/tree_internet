#include "graph.hpp"

#include <algorithm>
#include <queue>
#include <stdexcept>

namespace mstlab {

Graph::Graph(int n) : n_(n) {
    if (n < 0) {
        throw std::invalid_argument("Graph: vertex count cannot be negative");
    }
    adjacency_.resize(static_cast<std::size_t>(n));
}

int Graph::addEdge(int u, int v, long long weight) {
    if (u < 0 || u >= n_ || v < 0 || v >= n_) {
        throw std::invalid_argument("Graph::addEdge: vertex out of range");
    }
    if (u == v) {
        throw std::invalid_argument("Graph::addEdge: self-loop is not supported");
    }

    const int id = nextEdgeId_++;
    edges_.push_back(Edge{id, u, v, weight});
    adjacency_[u].push_back(Adjacent{v, id, weight});
    adjacency_[v].push_back(Adjacent{u, id, weight});
    return id;
}

void Graph::setVertexPosition(int vertex, double x, double y) {
    if (vertex < 0 || vertex >= n_) {
        throw std::out_of_range("Graph::setVertexPosition: vertex out of range");
    }
    if (positions_.size() != static_cast<std::size_t>(n_)) {
        positions_.assign(static_cast<std::size_t>(n_), VertexPosition{});
    }
    positions_[static_cast<std::size_t>(vertex)] = VertexPosition{x, y};
}

bool Graph::removeEdge(int edgeId) {
    const auto it = std::find_if(
        edges_.begin(), edges_.end(),
        [edgeId](const Edge& e) { return e.id == edgeId; });
    if (it == edges_.end()) {
        return false;
    }

    const int u = it->u;
    const int v = it->v;
    edges_.erase(it);

    auto eraseFromAdjacency = [edgeId](std::vector<Adjacent>& list) {
        list.erase(
            std::remove_if(
                list.begin(), list.end(),
                [edgeId](const Adjacent& a) { return a.edgeId == edgeId; }),
            list.end());
    };
    eraseFromAdjacency(adjacency_[u]);
    eraseFromAdjacency(adjacency_[v]);
    return true;
}

std::optional<Graph::Edge> Graph::findEdge(int edgeId) const {
    for (const Edge& e : edges_) {
        if (e.id == edgeId) {
            return e;
        }
    }
    return std::nullopt;
}

std::vector<int> Graph::connectedComponents() const {
    std::vector<int> component(n_, -1);
    int nextComponent = 0;

    for (int start = 0; start < n_; ++start) {
        if (component[start] != -1) {
            continue;
        }

        std::queue<int> q;
        q.push(start);
        component[start] = nextComponent;

        while (!q.empty()) {
            const int u = q.front();
            q.pop();
            for (const Adjacent& edge : adjacency_[u]) {
                if (component[edge.to] == -1) {
                    component[edge.to] = nextComponent;
                    q.push(edge.to);
                }
            }
        }
        ++nextComponent;
    }

    return component;
}

bool Graph::isConnected() const {
    if (n_ == 0) {
        return false;
    }
    if (n_ == 1) {
        return true;
    }

    const std::vector<int> component = connectedComponents();
    for (int i = 1; i < n_; ++i) {
        if (component[i] != component[0]) {
            return false;
        }
    }
    return true;
}

Graph Graph::withoutVertex(int vertex) const {
    if (vertex < 0 || vertex >= n_) {
        throw std::out_of_range("Graph::withoutVertex: vertex out of range");
    }

    std::vector<int> newIndex(n_, -1);
    int nextIndex = 0;
    for (int oldVertex = 0; oldVertex < n_; ++oldVertex) {
        if (oldVertex != vertex) {
            newIndex[oldVertex] = nextIndex++;
        }
    }

    Graph result(n_ - 1);
    if (hasVertexPositions()) {
        for (int oldVertex = 0; oldVertex < n_; ++oldVertex) {
            if (oldVertex == vertex) {
                continue;
            }
            const VertexPosition& position =
                positions_[static_cast<std::size_t>(oldVertex)];
            result.setVertexPosition(
                newIndex[oldVertex], position.x, position.y);
        }
    }
    for (const Edge& edge : edges_) {
        if (edge.u == vertex || edge.v == vertex) {
            continue;
        }
        result.addEdge(newIndex[edge.u], newIndex[edge.v], edge.weight);
    }
    return result;
}

}  // namespace mstlab
