#pragma once

#include <optional>
#include <vector>

namespace mstlab {

// 无向带权图。
// 顶点编号为 0..n-1；边有唯一 id；允许平行边（生成器/演示通常构造简单图）。
class Graph {
public:
    struct Edge {
        int id = -1;
        int u = -1;
        int v = -1;
        long long weight = 0;
    };

    struct Adjacent {
        int to = -1;
        int edgeId = -1;
        long long weight = 0;
    };

    struct VertexPosition {
        double x = 0.0;
        double y = 0.0;
    };

    explicit Graph(int n = 0);

    int vertexCount() const noexcept { return n_; }
    int edgeCount() const noexcept { return static_cast<int>(edges_.size()); }
    const std::vector<Edge>& edges() const noexcept { return edges_; }
    const std::vector<std::vector<Adjacent>>& adjacency() const noexcept { return adjacency_; }
    const std::vector<VertexPosition>& vertexPositions() const noexcept {
        return positions_;
    }
    bool hasVertexPositions() const noexcept {
        return n_ > 0 && positions_.size() == static_cast<std::size_t>(n_);
    }

    // 设置顶点二维坐标；只应在构造图时使用。
    void setVertexPosition(int vertex, double x, double y);

    // 返回新边的 id。自环和越界顶点会抛出 std::invalid_argument。
    int addEdge(int u, int v, long long weight);

    // 删除指定边；成功返回 true。
    bool removeEdge(int edgeId);

    std::optional<Edge> findEdge(int edgeId) const;

    // 空图返回 false；单个顶点视为连通。
    bool isConnected() const;

    // 返回每个顶点所属连通分量的编号；空图返回空数组。
    std::vector<int> connectedComponents() const;

    // 返回删除一个顶点及其关联边后的新图。
    // 新图顶点重新编号为 0..n-2，编号映射由调用方自行计算。
    Graph withoutVertex(int vertex) const;

private:
    int n_ = 0;
    int nextEdgeId_ = 0;
    std::vector<Edge> edges_;
    std::vector<std::vector<Adjacent>> adjacency_;
    std::vector<VertexPosition> positions_;
};

}  // namespace mstlab
