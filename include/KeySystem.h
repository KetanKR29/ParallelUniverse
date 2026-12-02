#pragma once

#include "KeyPickup.h"
#include "ObstacleManager.h"
#include "Portal.h"
#include "raylib.h"

// Manages the universe-switch key pickup: spawn, collection, respawn, and
// tracking of whether universe switching is unlocked.
// After the key is collected, it also spawns drive-through portals every
// 200-300 m that switch universes when entered.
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

    // Portal access
    bool IsPortalActive() const { return m_portal.IsActive(); }
    Vector3 GetPortalPosition() const { return m_portal.GetPosition(); }

    // Call when the player presses the switch key while near an active key.
    bool TryCollect(const Vector3& preyPosition);

    // Call when the player drives through an active portal.
    bool TryTriggerPortal(const Vector3& preyPosition, float distanceTravelled);

    float GetCollectBannerRemaining() const { return m_collectBannerTimer; }

    void Reset();

private:
    KeyPickup m_key;
    Portal m_portal;
    bool m_universeSwitchUnlocked;
    float m_lastSpawnDistance;
    float m_nextRespawnDistance;
    float m_collectBannerTimer;

    // Portal spawning: next distance at which a portal should spawn
    float m_nextPortalDistance;
    float m_portalSpawnInterval;

    void SpawnPortal(float preyZ, float distanceTravelled,
                     const ObstacleManager& obstacles);
};
