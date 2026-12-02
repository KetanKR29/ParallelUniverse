#pragma once

#include "ds/Heap.h"
#include "Obstacle.h"
#include "raylib.h"

// Min-heap comparator for obstacles keyed by Z (smallest Z = most forward).
struct ObstacleZLess {
    bool operator()(const Obstacle& a, const Obstacle& b) const {
        return a.GetPosition().z < b.GetPosition().z;
    }
};

// Obstacle manager using a hand-written min-heap (keyed by Z) instead of
// std::vector.
// Behaviour: Uses Heap<T> (O(log n) push/pop, O(1) top) for obstacle
// storage; O(n) scan for lane queries and despawn.
// Difficulty ramp: obstacle spawn spacing shrinks toward MIN over the first
// OBSTACLE_RAMP_TIME seconds, making obstacles spawn more frequently as the
// run progresses.
class ObstacleManager {
public:
    ObstacleManager();
    void Update(float preyZ, float dt);
    void Draw(Config::Universe u) const;

    const Heap<Obstacle, ObstacleZLess>& GetObstacles() const {
        return m_obstacles;
    }

    // O(n) scan - is the lane blocked by an obstacle ahead within dist?
    bool IsLaneBlocked(int lane, float zAhead, float dist) const;

    // Deactivate all obstacles within radius of point (used to clear space
    // around a newly spawned portal so nothing blocks the drive-through).
    void ClearRadius(float x, float z, float radius);

private:
    Heap<Obstacle, ObstacleZLess> m_obstacles;
    float m_lastSpawnZ;
    float m_nextSpacing;
    float m_runTime;      // seconds elapsed in the current run (for ramp)
};
