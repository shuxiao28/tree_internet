#pragma once

#include <stdexcept>
#include <utility>
#include <vector>

namespace mstlab {

// 并查集：路径压缩 + 按大小合并。
class UnionFind {
public:
    explicit UnionFind(int n) : parent_(n), size_(n, 1), componentCount_(n) {
        for (int i = 0; i < n; ++i) {
            parent_[i] = i;
        }
    }

    int find(int x) {
        if (x < 0 || x >= static_cast<int>(parent_.size())) {
            throw std::out_of_range("UnionFind::find: vertex out of range");
        }
        int root = x;
        while (parent_[root] != root) {
            root = parent_[root];
        }
        while (parent_[x] != x) {
            const int next = parent_[x];
            parent_[x] = root;
            x = next;
        }
        return root;
    }

    bool unite(int a, int b) {
        int ra = find(a);
        int rb = find(b);
        if (ra == rb) {
            return false;
        }
        if (size_[ra] < size_[rb]) {
            std::swap(ra, rb);
        }
        parent_[rb] = ra;
        size_[ra] += size_[rb];
        --componentCount_;
        return true;
    }

    bool connected(int a, int b) {
        return find(a) == find(b);
    }

    int componentCount() const noexcept { return componentCount_; }

private:
    std::vector<int> parent_;
    std::vector<int> size_;
    int componentCount_ = 0;
};

}  // namespace mstlab
