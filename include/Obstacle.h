#pragma once

#include "Config.h"
#include "raylib.h"

class Obstacle {
public:
    Obstacle();
    void Setup(int lane, float z);
    void Update(float dt);
    void Draw(Config::Universe u) const;

    bool IsActive() const { return m_active; }
    void Deactivate() { m_active = false; }
    int GetLane() const { return m_lane; }
    Vector3 GetPosition() const { return m_position; }
    BoundingBox GetBounds() const;

private:
    Vector3 m_position;
    int m_lane;
    int m_type;   // 0=barrel, 1=cone, 2=barricade (seeded random)
    bool m_active;
};
