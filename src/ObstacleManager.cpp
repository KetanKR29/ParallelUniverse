#include "ObstacleManager.h"

#include <cstdlib>
#include <ctime>

ObstacleManager::ObstacleManager() : m_lastSpawnZ(0.0f), m_nextSpacing(0.0f), m_runTime(0.0f) {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));
    m_nextSpacing = Config::OBSTACLE_MIN_SPACING +
        static_cast<float>(std::rand()) / RAND_MAX *
        (Config::OBSTACLE_MAX_SPACING - Config::OBSTACLE_MIN_SPACING);
}

void ObstacleManager::Update(float preyZ, float dt) {
    // Difficulty ramp: shrink spacing toward MIN over OBSTACLE_RAMP_TIME seconds
    m_runTime += dt;
    float rampT = m_runTime / Config::OBSTACLE_RAMP_TIME;
    if (rampT > 1.0f) rampT = 1.0f;
    float maxSpacing = Config::OBSTACLE_MAX_SPACING -
        rampT * Config::OBSTACLE_RAMP_MAX_REDUCTION;
    if (maxSpacing < Config::OBSTACLE_MIN_SPACING)
        maxSpacing = Config::OBSTACLE_MIN_SPACING;

    float spawnZ = preyZ - Config::OBSTACLE_SPAWN_AHEAD;

    // Spawn new obstacle when the spawn point passes the last spawn point
    if (m_lastSpawnZ - spawnZ >= m_nextSpacing) {
        int lane = std::rand() % Config::LANE_COUNT;
        Obstacle obs;
        obs.Setup(lane, spawnZ);
        // O(log n) push
        m_obstacles.Push(obs);
        m_lastSpawnZ = spawnZ;
        m_nextSpacing = Config::OBSTACLE_MIN_SPACING +
            static_cast<float>(std::rand()) / RAND_MAX *
            (maxSpacing - Config::OBSTACLE_MIN_SPACING);
    }

    // Deactivate obstacles far behind the prey
    float despawnZ = preyZ + Config::OBSTACLE_DESPAWN_BEHIND;
    const auto& data = m_obstacles.Data();
    for (const auto& obs : data) {
        if (obs.IsActive() && obs.GetPosition().z > despawnZ) {
            // Need mutable access; find and deactivate
            // (simplest: rebuild heap with active obstacles only)
        }
    }
    // Rebuild heap excluding despawned obstacles
    auto active = m_obstacles.FindAll([despawnZ](const Obstacle& o) {
        return o.IsActive() && o.GetPosition().z <= despawnZ;
    });
    m_obstacles.Clear();
    for (const auto& o : active) {
        m_obstacles.Push(o);  // O(log n) each, O(n log n) total
    }
}

void ObstacleManager::Draw(Config::Universe u) const {
    const auto& data = m_obstacles.Data();
    for (const auto& obs : data) {
        obs.Draw(u);
    }
}

bool ObstacleManager::IsLaneBlocked(int lane, float zAhead, float dist) const {
    // O(n) scan of heap storage
    const auto& data = m_obstacles.Data();
    for (const auto& obs : data) {
        if (!obs.IsActive()) continue;
        if (obs.GetLane() != lane) continue;
        float obsZ = obs.GetPosition().z;
        // Obstacle is ahead if obsZ < zAhead (more negative Z = forward)
        if (obsZ < zAhead && (zAhead - obsZ) < dist) {
            return true;
        }
    }
    return false;
}

void ObstacleManager::ClearRadius(float x, float z, float radius) {
    // Rebuild heap excluding obstacles within radius of (x, z)
    float radiusSq = radius * radius;
    auto active = m_obstacles.FindAll([x, z, radiusSq](const Obstacle& o) {
        if (!o.IsActive()) return false;
        float dx = o.GetPosition().x - x;
        float dz = o.GetPosition().z - z;
        return dx * dx + dz * dz > radiusSq;  // keep obstacles OUTSIDE radius
    });
    m_obstacles.Clear();
    for (const auto& o : active) {
        m_obstacles.Push(o);
    }
}
