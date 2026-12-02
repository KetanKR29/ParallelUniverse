#pragma once

#include <vector>
#include "raylib.h"

// ---------------------------------------------------------------------------
// ParticleSystem: fixed pool of particles for sparkles and impact flashes.
// No per-frame allocation: all particles are pre-allocated and reused.
// Max particle count is capped at PARTICLE_MAX from Config.h.
// ---------------------------------------------------------------------------
struct Particle {
    Vector3 position = {0, 0, 0};
    Vector3 velocity = {0, 0, 0};
    Color color = {255, 255, 255, 255};
    float life = 0.0f;     // remaining life in seconds
    float maxLife = 0.0f;  // total life at spawn
    bool active = false;
    float size = 1.0f;
};

class ParticleSystem {
public:
    explicit ParticleSystem(int maxParticles);
    ~ParticleSystem() = default;

    // Emit a burst of sparkles at position with given colour and count.
    void EmitSparkles(const Vector3& position, Color colour, int count,
                      float speed = 2.0f, float life = 0.6f);

    // Emit an impact flash: expanding ring plus outward sparks.
    void EmitImpact(const Vector3& position, Color colour,
                    float maxRadius = 3.0f, float duration = 0.25f,
                    int sparkCount = 12);

    // Emit an exhaust puff: slow-rising dark smoke cloud.
    // Emits a single puff that drifts up and fades over ~1 second.
    void EmitExhaust(const Vector3& position);

    // Update all active particles. Returns count of active particles.
    int Update(float dt);

    // Draw all active particles. Call within BeginMode3D/EndMode3D.
    void Draw() const;

    int ActiveCount() const { return m_activeCount; }

private:
    std::vector<Particle> m_particles;
    int m_maxParticles;
    int m_activeCount;

    Particle& GetFreeParticle();
};
