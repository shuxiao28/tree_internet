#pragma once

#include <string>

namespace mstlab {

// 算法产生的动画事件。UI 只需要按顺序播放这些事件。
enum class AnimationEventType {
    AlgorithmStart,
    VertexSelected,
    KeyUpdated,
    EdgeConsidered,
    EdgeAccepted,
    EdgeRejected,
    Union,
    AlgorithmFinished
};

struct AnimationEvent {
    AnimationEventType type = AnimationEventType::AlgorithmStart;
    int vertex = -1;
    int other = -1;
    int edgeId = -1;
    long long weight = 0;
    std::string message;
};

inline const char* animationEventTypeName(AnimationEventType type) {
    switch (type) {
        case AnimationEventType::AlgorithmStart:
            return "AlgorithmStart";
        case AnimationEventType::VertexSelected:
            return "VertexSelected";
        case AnimationEventType::KeyUpdated:
            return "KeyUpdated";
        case AnimationEventType::EdgeConsidered:
            return "EdgeConsidered";
        case AnimationEventType::EdgeAccepted:
            return "EdgeAccepted";
        case AnimationEventType::EdgeRejected:
            return "EdgeRejected";
        case AnimationEventType::Union:
            return "Union";
        case AnimationEventType::AlgorithmFinished:
            return "AlgorithmFinished";
    }
    return "Unknown";
}

}  // namespace mstlab
