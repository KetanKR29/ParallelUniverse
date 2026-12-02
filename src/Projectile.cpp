#include "Projectile.h"

#include <cmath>

#include "rlgl.h"
#include "VisualConfig.h"
#include "VisualDraw.h"

Projectile::Projectile()
    : m_lifetime(0.0f), m_lane(1), m_alive(false) {
    m_position = {0.0f, 0.0f, 0.0f};
    m_velocity = {0.0f, 0.0f, 0.0f};
}

void Projectile::Setup(const Vector3& position, float speed, int lane) {
    m_position = position;
    m_position.y = Config::PROJECTILE_SIZE_Y * 0.5f;
    // Travels toward +Z (backward, behind the hunter)
    m_velocity = {0.0f, 0.0f, speed};
    m_lifetime = Config::PROJECTILE_LIFETIME;
    m_lane = lane;
    m_alive = true;
    m_trailPositions.clear();
}

void Projectile::Update(float dt) {
    if (!m_alive) return;
    // Record trail position before moving
    m_trailPositions.push_back(m_position);
    if (static_cast<int>(m_trailPositions.size()) > 
        VisualConfig::Bullet::TrailSegments) {
        m_trailPositions.erase(m_trailPositions.begin());
    }

    m_position.x += m_velocity.x * dt;
    m_position.y += m_velocity.y * dt;
    m_position.z += m_velocity.z * dt;
    m_lifetime -= dt;
    if (m_lifetime <= 0.0f) {
        m_alive = false;
    }
}

BoundingBox Projectile::GetBounds() const {
    Vector3 halfSize = {
        Config::PROJECTILE_SIZE_X * 0.5f,
        Config::PROJECTILE_SIZE_Y * 0.5f,
        Config::PROJECTILE_SIZE_Z * 0.5f,
    };
    BoundingBox box;
    box.min = {m_position.x - halfSize.x, m_position.y - halfSize.y,
               m_position.z - halfSize.z};
    box.max = {m_position.x + halfSize.x, m_position.y + halfSize.y,
               m_position.z + halfSize.z};
    return box;
}

void Projectile::Draw(Config::Universe u) const {
    if (!m_alive) return;

    // Bright emissive core colour per universe
    Color core = (u == Config::Universe::TWO)
                     ? (static_cast<int>(m_lifetime * 10.0f) % 2 == 0
                            ? VisualConfig::Bullet::CoreU2A
                            : VisualConfig::Bullet::CoreU2B)
                     : VisualConfig::Bullet::CoreU1;

    // Stretched trail made of fading translucent boxes behind the projectile
    for (size_t i = 0; i < m_trailPositions.size(); ++i) {
        float t = static_cast<float>(i) /
                  static_cast<float>(m_trailPositions.size() - 1);
        Color trailColor = {core.r, core.g, core.b,
                            static_cast<unsigned char>(120.0f * t * t)};
        Vector3 offset = {0.0f, 0.0f, -m_velocity.z * 
                          VisualConfig::Bullet::TrailSpacing * 
                          static_cast<float>(i)};
        Vector3 trailPos = {m_trailPositions[i].x + offset.x,
                            m_trailPositions[i].y + offset.y,
                            m_trailPositions[i].z + offset.z};
        float segSize = Config::PROJECTILE_SIZE_X * 0.5f * (0.5f + 0.5f * t);
        DrawCube(trailPos, segSize, segSize, segSize, trailColor);
    }

    // Small dark shadow under the projectile
    VisualDraw::DrawBlobShadow({m_position.x, 0.0f, m_position.z},
                               Config::PROJECTILE_SIZE_X * 0.5f, 90);

    // Additive glow: larger low-alpha billboards behind the core (HIGH only)
    if (VisualConfig::CurrentQuality() == VisualConfig::Quality::HIGH) {
        BeginBlendMode(BLEND_ADDITIVE);
        Color glow = core;
        glow.a = 100;
        DrawCube(m_position, Config::PROJECTILE_SIZE_X * 1.8f,
                 Config::PROJECTILE_SIZE_Y * 1.8f,
                 Config::PROJECTILE_SIZE_Z * 1.8f, glow);
        glow.a = 60;
        DrawCube(m_position, Config::PROJECTILE_SIZE_X * 2.6f,
                 Config::PROJECTILE_SIZE_Y * 2.6f,
                 Config::PROJECTILE_SIZE_Z * 2.6f, glow);
        EndBlendMode();
    }

    // Glowing projectile: core box with brighter centre
    DrawCube(m_position, Config::PROJECTILE_SIZE_X, Config::PROJECTILE_SIZE_Y,
             Config::PROJECTILE_SIZE_Z, core);
    DrawCube(m_position, Config::PROJECTILE_SIZE_X * 0.4f,
             Config::PROJECTILE_SIZE_Y * 0.4f, Config::PROJECTILE_SIZE_Z * 0.4f,
             {255, 255, 255, 255});
}

// Impact flash accessors are inline in the header.
