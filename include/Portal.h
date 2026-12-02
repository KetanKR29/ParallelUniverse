#pragma once

#include "Config.h"
#include "raylib.h"

// A drive-through portal that switches universes when the player enters it.
// Spawns ahead in a random lane after the key is collected.
// Visual: glowing spinning ring with a beam, distinct from the key.
class Portal {
public:
    Portal();
    ~Portal() = default;

    // Place the portal in a lane at z.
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
    bool m_active;
    float m_spinAngle;
    float m_bobOffset;
};
