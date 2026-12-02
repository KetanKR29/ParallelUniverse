#include "KeySystem.h"

#include <cstdlib>
#include <ctime>
#include "Config.h"

KeySystem::KeySystem()
    : m_universeSwitchUnlocked(false),
      m_lastSpawnDistance(0.0f),
      m_nextRespawnDistance(0.0f),
      m_collectBannerTimer(0.0f),
      m_nextPortalDistance(0.0f),
      m_portalSpawnInterval(0.0f) {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
}

void KeySystem::Update(float preyZ, float distanceTravelled, float dt,
                       const ObstacleManager& obstacles) {
    // Collect banner countdown
    if (m_collectBannerTimer > 0.0f) {
        m_collectBannerTimer -= dt;
        if (m_collectBannerTimer < 0.0f) m_collectBannerTimer = 0.0f;
    }

    // Key currently active: update it and check if it fell behind
    if (m_key.IsActive()) {
        m_key.Update(dt);

        // Key is behind the prey (prey passed it uncollected)
        // Prey z decreases as it moves forward; key is behind if key.z > prey.z + threshold
        if (m_key.GetPosition().z > preyZ + Config::KEY_RESPAWN_DISTANCE) {
            m_key.Deactivate();
            m_nextRespawnDistance = distanceTravelled +
                                    Config::KEY_RESPAWN_DISTANCE;
        }
        return;
    }

    // No active key: if unlocked, handle portal spawning instead
    if (m_universeSwitchUnlocked) {
        // Schedule first portal after key collection
        if (m_portalSpawnInterval == 0.0f) {
            m_portalSpawnInterval =
                Config::PORTAL_SPAWN_MIN_DISTANCE +
                static_cast<float>(std::rand()) / RAND_MAX *
                    (Config::PORTAL_SPAWN_MAX_DISTANCE -
                     Config::PORTAL_SPAWN_MIN_DISTANCE);
            m_nextPortalDistance = distanceTravelled + m_portalSpawnInterval;
        }

        // Spawn a new portal when the next distance is reached
        if (!m_portal.IsActive() &&
            distanceTravelled >= m_nextPortalDistance) {
            SpawnPortal(preyZ, distanceTravelled, obstacles);
        }

        // Update active portal
        if (m_portal.IsActive()) {
            m_portal.Update(dt);

            // Portal behind prey (passed untriggered) -> deactivate and reschedule
            if (m_portal.GetPosition().z > preyZ +
                    Config::KEY_RESPAWN_DISTANCE) {
                m_portal.Deactivate();
                m_portalSpawnInterval =
                    Config::PORTAL_SPAWN_MIN_DISTANCE +
                    static_cast<float>(std::rand()) / RAND_MAX *
                        (Config::PORTAL_SPAWN_MAX_DISTANCE -
                         Config::PORTAL_SPAWN_MIN_DISTANCE);
                m_nextPortalDistance = distanceTravelled +
                                       m_portalSpawnInterval;
            }
        }
        return;
    }

    // Not yet unlocked: decide whether to spawn a key
    float spawnThreshold = Config::KEY_FIRST_SPAWN_DISTANCE;

    if (!m_universeSwitchUnlocked &&
        distanceTravelled >= spawnThreshold &&
        distanceTravelled >= m_nextRespawnDistance) {
        // Pick a random lane
        int lane = std::rand() % Config::LANE_COUNT;
        float spawnZ = preyZ - Config::KEY_SPAWN_AHEAD;

        // Avoid overlapping an obstacle: try shifting Z or lane
        bool blocked = true;
        int attempts = 0;
        while (blocked && attempts < 20) {
            blocked = false;
            // Check obstacle overlap at this spawn point
            const auto& obsList = obstacles.GetObstacles();
            for (const auto& obs : obsList.Data()) {
                if (!obs.IsActive()) continue;
                if (obs.GetLane() != lane) continue;
                float obsZ = obs.GetPosition().z;
                // Obstacle ahead of key (more negative Z = forward)
                if (obsZ < spawnZ && (spawnZ - obsZ) < 10.0f) {
                    blocked = true;
                    break;
                }
            }
            if (blocked) {
                // Try a different lane or shift Z back
                lane = (lane + 1) % Config::LANE_COUNT;
                spawnZ -= 5.0f;
                attempts++;
            }
        }

        m_key.Setup(lane, spawnZ);
        m_lastSpawnDistance = distanceTravelled;
    }
}

void KeySystem::SpawnPortal(float preyZ, float distanceTravelled,
                            const ObstacleManager& obstacles) {
    // Pick a random lane ahead of the prey
    int lane = std::rand() % Config::LANE_COUNT;
    float spawnZ = preyZ - Config::PORTAL_SPAWN_AHEAD;

    // Avoid overlapping an obstacle at the portal spawn point
    bool blocked = true;
    int attempts = 0;
    while (blocked && attempts < 20) {
        blocked = false;
        const auto& obsList = obstacles.GetObstacles();
        for (const auto& obs : obsList.Data()) {
            if (!obs.IsActive()) continue;
            if (obs.GetLane() != lane) continue;
            float obsZ = obs.GetPosition().z;
            if (obsZ < spawnZ && (spawnZ - obsZ) < 10.0f) {
                blocked = true;
                break;
            }
        }
        if (blocked) {
            lane = (lane + 1) % Config::LANE_COUNT;
            spawnZ -= 5.0f;
            attempts++;
        }
    }

    m_portal.Setup(lane, spawnZ);

    // Clear obstacles around the portal so nothing blocks the drive-through
    obstacles.ClearRadius(m_portal.GetPosition().x,
                          m_portal.GetPosition().z,
                          static_cast<float>(Config::PORTAL_CLEAR_RADIUS));
}

bool KeySystem::TryCollect(const Vector3& preyPosition) {
    if (!m_key.IsActive()) return false;

    float dx = preyPosition.x - m_key.GetPosition().x;
    float dz = preyPosition.z - m_key.GetPosition().z;
    float distSq = dx * dx + dz * dz;
    float radiusSq = Config::KEY_PICKUP_RADIUS * Config::KEY_PICKUP_RADIUS;

    if (distSq <= radiusSq) {
        m_universeSwitchUnlocked = true;
        m_key.Deactivate();
        m_collectBannerTimer = 2.0f;
        // Schedule first portal after collection
        m_portalSpawnInterval = 0.0f;  // forces scheduling on next Update
        return true;
    }
    return false;
}

bool KeySystem::TryTriggerPortal(const Vector3& preyPosition,
                                 float distanceTravelled) {
    if (!m_portal.IsActive()) return false;

    float dx = preyPosition.x - m_portal.GetPosition().x;
    float dz = preyPosition.z - m_portal.GetPosition().z;
    float distSq = dx * dx + dz * dz;
    float radiusSq =
        Config::PORTAL_TRIGGER_RADIUS * Config::PORTAL_TRIGGER_RADIUS;

    if (distSq <= radiusSq) {
        m_portal.Deactivate();
        // Schedule next portal after this one is triggered
        m_portalSpawnInterval =
            Config::PORTAL_SPAWN_MIN_DISTANCE +
            static_cast<float>(std::rand()) / RAND_MAX *
                (Config::PORTAL_SPAWN_MAX_DISTANCE -
                 Config::PORTAL_SPAWN_MIN_DISTANCE);
        m_nextPortalDistance = distanceTravelled + m_portalSpawnInterval;
        return true;
    }
    return false;
}

void KeySystem::Draw(Config::Universe u) const {
    if (m_key.IsActive()) {
        m_key.Draw(u);
    }
    if (m_portal.IsActive()) {
        m_portal.Draw(u);
    }
}

void KeySystem::Reset() {
    m_universeSwitchUnlocked = false;
    m_key.Deactivate();
    m_portal.Deactivate();
    m_lastSpawnDistance = 0.0f;
    m_nextRespawnDistance = 0.0f;
    m_collectBannerTimer = 0.0f;
    m_nextPortalDistance = 0.0f;
    m_portalSpawnInterval = 0.0f;
}
