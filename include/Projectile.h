#pragma once

#include <vector>
#include "Config.h"
#include "raylib.h"

class Projectile {
public:
    Projectile();
    void Setup(const Vector3& position, float speed, int lane);
    void Update(float dt);
    void Draw(Config::Universe u) const;

    bool IsAlive() const { return m_alive; }
    void Kill() { m_alive = false; }
    BoundingBox GetBounds() const;
    Vector3 GetPosition() const { return m_position; }
    int GetLane() const { return m_lane; }

    float GetLifetime() const { return m_lifetime; }
    bool WasJustKilled() const { return m_wasKilled; }
    void MarkKilled() { m_wasKilled = true; }

private:
    Vector3 m_position;
    Vector3 m_velocity;
    float m_lifetime;
    int m_lane;
    bool m_alive;
    bool m_wasKilled;

    // Trail history for the visual stretch effect (behind the projectile)
    std::vector<Vector3> m_trailPositions;
};
