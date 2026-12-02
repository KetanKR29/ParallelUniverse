#pragma once

#include "ds/Queue.h"

// Holds timing only. Receives prey lane-change events and releases each one
// after U2_REACTION_DELAY seconds.
// Behaviour: Uses Queue<T> (O(1) enqueue/dequeue) instead of std::vector.
class ReactionSystem {
public:
    ReactionSystem();

    // Record that the prey changed to the given lane at the current time.
    // O(1) enqueue.
    void RecordLaneChange(int lane);

    // Pop a released event (delay elapsed) into lane. Returns true if one
    // was available. O(1) amortised.
    bool PopReleasedEvent(int& lane);

    void Update(float /*dt*/);  // kept for interface symmetry

private:
    struct LaneEvent {
        int lane;
        float timeRecorded;
    };
    Queue<LaneEvent> m_queue;
};
