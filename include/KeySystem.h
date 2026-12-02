#pragma once

#include "KeyPickup.h"
#include "ObstacleManager.h"
#include "raylib.h"

// Manages the universe-switch key pickup: spawn, collection, respawn, and
// tracking of whether universe switching is unlocked.
class KeySystem {
public:
    KeySystem();

    void Update(float preyZ, float distanceTravelled, float dt,
                const ObstacleManager& obstacles);
    void Draw(Config::Universe u) const;

    bool IsUnlocked() const { return m_universeSwitchUnlocked; }
    bool IsKeyActive() const { return m_key.IsActive(); }
    Vector3 GetKeyPosition() const { return m_key.GetPosition(); }
    int GetKeyLane() const { return m_key.GetLane(); }

    // Call when the player presses the switch key while near an active key.
    bool TryCollect(const Vector3& preyPosition);

    float GetCollectBannerRemaining() const { return m_collectBannerTimer; }

    void Reset();

private:
    KeyPickup m_key;
    bool m_universeSwitchUnlocked;
    float m_lastSpawnDistance;
    float m_nextRespawnDistance;
    float m_collectBannerTimer;
};
