#pragma once

#include "animation.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace mstlab {

struct PlaybackState {
    std::vector<int> acceptedEdges;
    std::vector<int> rejectedEdges;
    std::vector<int> selectedVertices;
    int currentEdge = -1;
    int currentVertex = -1;
    std::string description;
};

// 把算法产生的动画事件逐条转换为界面所需的高亮状态。
// 该类不依赖任何 UI 框架，可在命令行测试中验证。
class AnimationPlayback {
public:
    void setEvents(const std::vector<AnimationEvent>& events);
    void reset();

    // 处理下一条事件；没有下一条时返回 false。
    bool step();

    bool finished() const noexcept { return next_ >= events_.size(); }
    std::size_t eventIndex() const noexcept { return next_; }
    std::size_t eventCount() const noexcept { return events_.size(); }
    const PlaybackState& state() const noexcept { return state_; }

private:
    std::vector<AnimationEvent> events_;
    std::size_t next_ = 0;
    PlaybackState state_;

    void clearState();
    void apply(const AnimationEvent& event);
};

}  // namespace mstlab
