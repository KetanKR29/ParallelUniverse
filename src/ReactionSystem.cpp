#include "ReactionSystem.h"
#include "Config.h"
#include "raylib.h"

ReactionSystem::ReactionSystem() {}

void ReactionSystem::RecordLaneChange(int lane) {
    // O(1) enqueue
    LaneEvent ev;
    ev.lane = lane;
    ev.timeRecorded = (float)GetTime();
    m_queue.Enqueue(ev);
}

bool ReactionSystem::PopReleasedEvent(int& lane) {
    // O(1) peek + dequeue
    if (m_queue.Empty()) return false;
    float now = (float)GetTime();
    if (m_queue.Front().timeRecorded + Config::U2_REACTION_DELAY <= now) {
        lane = m_queue.Front().lane;
        m_queue.Dequeue();
        return true;
    }
    return false;
}

void ReactionSystem::Update(float /*dt*/) {
    // Timing is checked lazily in PopReleasedEvent via GetTime().
}
