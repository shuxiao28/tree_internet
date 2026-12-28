#include "animation_playback.hpp"

#include <algorithm>

namespace mstlab {

namespace {

void addUnique(std::vector<int>& values, int value) {
    if (value >= 0 &&
        std::find(values.begin(), values.end(), value) == values.end()) {
        values.push_back(value);
    }
}

void removeValue(std::vector<int>& values, int value) {
    values.erase(std::remove(values.begin(), values.end(), value), values.end());
}

}  // namespace

void AnimationPlayback::setEvents(const std::vector<AnimationEvent>& events) {
    events_ = events;
    next_ = 0;
    clearState();
}

void AnimationPlayback::reset() {
    next_ = 0;
    clearState();
}

void AnimationPlayback::clearState() {
    state_ = PlaybackState{};
}

void AnimationPlayback::apply(const AnimationEvent& event) {
    switch (event.type) {
        case AnimationEventType::AlgorithmStart:
            clearState();
            break;
        case AnimationEventType::VertexSelected:
            addUnique(state_.selectedVertices, event.vertex);
            if (event.edgeId >= 0) {
                addUnique(state_.acceptedEdges, event.edgeId);
                removeValue(state_.rejectedEdges, event.edgeId);
            }
            state_.currentEdge = -1;
            state_.currentVertex = event.vertex;
            break;
        case AnimationEventType::KeyUpdated:
            state_.currentEdge = -1;
            state_.currentVertex = event.vertex;
            break;
        case AnimationEventType::EdgeConsidered:
            state_.currentEdge = event.edgeId;
            state_.currentVertex = event.vertex;
            break;
        case AnimationEventType::EdgeAccepted:
            addUnique(state_.acceptedEdges, event.edgeId);
            removeValue(state_.rejectedEdges, event.edgeId);
            state_.currentEdge = -1;
            state_.currentVertex = -1;
            break;
        case AnimationEventType::EdgeRejected:
            addUnique(state_.rejectedEdges, event.edgeId);
            removeValue(state_.acceptedEdges, event.edgeId);
            state_.currentEdge = -1;
            state_.currentVertex = -1;
            break;
        case AnimationEventType::Union:
            state_.currentEdge = -1;
            state_.currentVertex = -1;
            break;
        case AnimationEventType::AlgorithmFinished:
            state_.currentEdge = -1;
            state_.currentVertex = -1;
            break;
    }
    state_.description = event.message;
}

bool AnimationPlayback::step() {
    if (next_ >= events_.size()) {
        return false;
    }
    apply(events_[next_]);
    ++next_;
    return true;
}

}  // namespace mstlab
