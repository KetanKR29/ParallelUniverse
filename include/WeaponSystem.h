#pragma once

#include <vector>
#include "Projectile.h"
#include "ParticleSystem.h"
#include "raylib.h"

// WeaponSystem handles the hunter's continuous firing rhythm in Universe 2.
// It fires projectiles backward (+Z) at a target lane with interval, burst,
// and difficulty-ramp timing. No telegraph wind-up—just a short muzzle flash
// at the moment of fire.
// Behaviour: Encapsulation (fire timing isolated), O(n) per frame where
// n = active projectiles.
class WeaponSystem {
public:
    WeaponSystem();

    // Call every frame while in Universe 2 and PLAYING.
    // hunterPosition / hunterLane: the hunter's current position and lane.
    // targetLane: lane to fire at (-1 = hunter's current lane).
    // difficultyRamp: 0.0 to 1.0, scales fire interval (0 = slow, 1 = fast).
    void Update(float dt, const Vector3& hunterPosition, int hunterLane,
                int targetLane, float difficultyRamp);

    void Draw(Config::Universe u) const;

    const std::vector<Projectile>& GetProjectiles() const { return m_projectiles; }
    std::vector<Projectile>& GetProjectilesMutable() { return m_projectiles; }

    // Spawn an impact flash at a world position (used on projectile hit).
    void SpawnImpact(const Vector3& position, Config::Universe u);

    // HUD helpers
    float GetFireRate() const;        // current bullets per second
    int GetLanesWithBullets() const;  // lanes that have at least one active bullet
    bool IsFiring() const { return m_fireTimer <= 0.0f && m_burstPauseTimer <= 0.0f; }

    void Reset();

private:
    std::vector<Projectile> m_projectiles;

    // Timing
    float m_fireTimer;         // counts down to next shot
    int m_burstCount;          // shots fired in current burst
    float m_burstPauseTimer;   // pause between bursts
    float m_telegraphTimer;    // muzzle flash duration (U2_TELEGRAPH_TIME)

    // Derived fire interval (affected by difficulty ramp)
    float m_fireInterval;

    // Last fired lane (for muzzle flash position)
    int m_lastFireLane;
    Vector3 m_lastFirePosition;
    ParticleSystem m_impactParticles;
};
