#include "WeaponSystem.h"

#include "Config.h"
#include "ParticleSystem.h"
#include "VisualConfig.h"

WeaponSystem::WeaponSystem()
    : m_fireTimer(Config::U2_FIRE_INTERVAL),
      m_burstCount(0),
      m_burstPauseTimer(0.0f),
      m_telegraphTimer(0.0f),
      m_fireInterval(Config::U2_FIRE_INTERVAL),
      m_lastFireLane(1),
      m_lastFirePosition{0.0f, 0.0f, 0.0f},
      m_impactParticles(64) {}

void WeaponSystem::Update(float dt, const Vector3& hunterPosition,
                          int hunterLane, int targetLane, float difficultyRamp) {
    // Update impact particles
    m_impactParticles.Update(dt);

    // Clamp difficulty
    if (difficultyRamp < 0.0f) difficultyRamp = 0.0f;
    if (difficultyRamp > 1.0f) difficultyRamp = 1.0f;

    // Compute current fire interval with difficulty ramp
    m_fireInterval = Config::U2_FIRE_INTERVAL -
        (Config::U2_FIRE_INTERVAL - Config::U2_FIRE_INTERVAL_MIN) * difficultyRamp;
    if (m_fireInterval < Config::U2_FIRE_INTERVAL_MIN)
        m_fireInterval = Config::U2_FIRE_INTERVAL_MIN;

    // Determine effective target lane (-1 = hunter's current lane)
    int effectiveLane = (targetLane < 0) ? hunterLane : targetLane;

    // Muzzle flash countdown
    if (m_telegraphTimer > 0.0f) {
        m_telegraphTimer -= dt;
        if (m_telegraphTimer < 0.0f) m_telegraphTimer = 0.0f;
    }

    // Burst pause countdown
    if (m_burstPauseTimer > 0.0f) {
        m_burstPauseTimer -= dt;
        if (m_burstPauseTimer < 0.0f) {
            m_burstPauseTimer = 0.0f;
            m_burstCount = 0;
        }
    }

    // Count lanes with active bullets (for "never fill all 3 lanes" rule)
    int lanesWithBullets = 0;
    bool laneHasBullet[Config::LANE_COUNT] = {false, false, false};
    for (const auto& p : m_projectiles) {
        if (p.IsAlive()) {
            int lane = p.GetLane();
            if (lane >= 0 && lane < Config::LANE_COUNT && !laneHasBullet[lane]) {
                laneHasBullet[lane] = true;
                ++lanesWithBullets;
            }
        }
    }

    // Update projectiles and clean up expired ones
    auto it = m_projectiles.begin();
    while (it != m_projectiles.end()) {
        it->Update(dt);
        // Remove if dead or passed far behind the camera (z > hunterZ + 100)
        if (!it->IsAlive() || it->GetPosition().z > hunterPosition.z + 100.0f) {
            it = m_projectiles.erase(it);
        } else {
            ++it;
        }
    }

    // Fire logic: only if not in burst pause and not all lanes filled
    if (m_burstPauseTimer <= 0.0f && lanesWithBullets < Config::LANE_COUNT) {
        m_fireTimer -= dt;

        // Muzzle flash just before firing
        if (m_fireTimer <= 0.0f && m_telegraphTimer <= 0.0f) {
            // Start muzzle flash
            m_telegraphTimer = Config::U2_TELEGRAPH_TIME;
            m_lastFireLane = effectiveLane;
            m_lastFirePosition = hunterPosition;
            m_lastFirePosition.y = Config::PROJECTILE_SIZE_Y * 0.5f;
            m_lastFirePosition.x = Config::LANE_CENTER_X[effectiveLane];

            // Fire the projectile immediately (flash and shot are simultaneous)
            Projectile p;
            p.Setup(m_lastFirePosition, Config::PROJECTILE_SPEED, effectiveLane);
            m_projectiles.push_back(p);

            ++m_burstCount;
            m_fireTimer = m_fireInterval;

            // Burst complete -> pause
            if (m_burstCount >= Config::U2_BURST_SIZE) {
                m_burstCount = 0;
                m_burstPauseTimer = Config::U2_BURST_PAUSE;
            }
        }
    }
}

void WeaponSystem::Draw(Config::Universe u) const {
    for (const auto& p : m_projectiles) {
        p.Draw(u);
    }
    // Muzzle flash at last fire position
    if (m_telegraphTimer > 0.0f) {
        float flash = 1.0f - (m_telegraphTimer / Config::U2_TELEGRAPH_TIME);
        Color c = {255, 255, 0, (unsigned char)(150 + 105 * flash)};
        DrawCube(m_lastFirePosition, Config::PROJECTILE_SIZE_X * 1.5f,
                 Config::PROJECTILE_SIZE_Y * 1.5f, Config::PROJECTILE_SIZE_Z * 1.5f, c);
    }
}

void WeaponSystem::SpawnImpact(const Vector3& position, Config::Universe u) {
    Color colour = (u == Config::Universe::TWO)
                       ? VisualConfig::Bullet::CoreU2A
                       : VisualConfig::Bullet::CoreU1;
    m_impactParticles.EmitImpact(position, colour, 3.0f, 0.3f, 12);
}

float WeaponSystem::GetFireRate() const {
    if (m_fireInterval <= 0.0f) return 0.0f;
    return 1.0f / m_fireInterval;
}

int WeaponSystem::GetLanesWithBullets() const {
    bool laneHasBullet[Config::LANE_COUNT] = {false, false, false};
    int count = 0;
    for (const auto& p : m_projectiles) {
        if (p.IsAlive()) {
            int lane = p.GetLane();
            if (lane >= 0 && lane < Config::LANE_COUNT && !laneHasBullet[lane]) {
                laneHasBullet[lane] = true;
                ++count;
            }
        }
    }
    return count;
}

void WeaponSystem::Reset() {
    m_projectiles.clear();
    m_fireTimer = m_fireInterval;
    m_burstCount = 0;
    m_burstPauseTimer = 0.0f;
    m_telegraphTimer = 0.0f;
    m_fireInterval = Config::U2_FIRE_INTERVAL;
    m_lastFireLane = 1;
    m_lastFirePosition = {0.0f, 0.0f, 0.0f};
}
