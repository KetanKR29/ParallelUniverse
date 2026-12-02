#include "ParticleSystem.h"

#include <cmath>
#include <cstdlib>

#include "rlgl.h"

ParticleSystem::ParticleSystem(int maxParticles)
    : m_maxParticles(maxParticles), m_activeCount(0) {
    m_particles.resize(static_cast<size_t>(maxParticles));
}

Particle& ParticleSystem::GetFreeParticle() {
    // Reuse an inactive particle; if none free, recycle the oldest active one.
    for (auto& p : m_particles) {
        if (!p.active) {
            p.active = true;
            ++m_activeCount;
            return p;
        }
    }
    // Pool exhausted: take the first particle (oldest) and restart it.
    m_particles[0].active = true;
    return m_particles[0];
}

void ParticleSystem::EmitSparkles(const Vector3& position, Color colour,
                                  int count, float speed, float life) {
    for (int i = 0; i < count; ++i) {
        Particle& p = GetFreeParticle();
        p.position = position;
        // Random direction on a sphere
        float theta = static_cast<float>(std::rand()) / RAND_MAX * 6.283185f;
        float phi = static_cast<float>(std::rand()) / RAND_MAX * 3.141592f;
        float s = static_cast<float>(std::rand()) / RAND_MAX * speed;
        p.velocity = {std::sinf(phi) * std::cosf(theta) * s,
                      std::cosf(phi) * s,
                      std::sinf(phi) * std::sinf(theta) * s};
        p.color = colour;
        p.life = life * (0.7f + 0.6f *
                        (static_cast<float>(std::rand()) / RAND_MAX));
        p.maxLife = p.life;
        p.size = 0.15f + 0.1f * (static_cast<float>(std::rand()) / RAND_MAX);
    }
}

void ParticleSystem::EmitImpact(const Vector3& position, Color colour,
                                float maxRadius, float duration,
                                int sparkCount) {
    // Expanding ring drawn as a thin growing circle via sparkles in a ring.
    int ringSegments = 16;
    for (int i = 0; i < ringSegments; ++i) {
        Particle& p = GetFreeParticle();
        float angle = (static_cast<float>(i) / ringSegments) * 6.283185f;
        p.position = position;
        p.velocity = {std::cosf(angle) * 0.5f, 0.0f,
                      std::sinf(angle) * 0.5f}; // grows in Update via life
        p.color = {colour.r, colour.g, colour.b, 200};
        p.life = duration;
        p.maxLife = duration;
        p.size = 0.05f;
        // Store radius intent in velocity.x for simplicity
        p.velocity.x = maxRadius;
        p.velocity.y = duration;
        p.velocity.z = static_cast<float>(angle);
    }
    // Outward sparks
    EmitSparkles(position, colour, sparkCount, 4.0f, duration * 0.8f);
}

void ParticleSystem::EmitExhaust(const Vector3& position) {
    Particle& p = GetFreeParticle();
    p.position = position;
    p.position.y -= 0.5f;  // below car
    p.velocity = {0.0f, 0.8f, 0.0f};  // slow rise
    p.color = {60, 60, 70, 180};  // dark grey smoke
    p.life = 1.0f;
    p.maxLife = 1.0f;
    p.size = 0.6f;
}

int ParticleSystem::Update(float dt) {
    m_activeCount = 0;
    for (auto& p : m_particles) {
        if (!p.active) continue;
        p.position.x += p.velocity.x * dt;
        p.position.y += p.velocity.y * dt;
        p.position.z += p.velocity.z * dt;
        p.life -= dt;
        if (p.life <= 0.0f) {
            p.active = false;
        } else {
            ++m_activeCount;
            // Fade out
            float t = p.life / p.maxLife;
            unsigned char a = static_cast<unsigned char>(255.0f * t * t);
            p.color.a = a;
            p.size *= 0.95f;
        }
    }
    return m_activeCount;
}

void ParticleSystem::Draw() const {
    for (const auto& p : m_particles) {
        if (!p.active) continue;
        DrawCube(p.position, p.size, p.size, p.size, p.color);
    }
}
