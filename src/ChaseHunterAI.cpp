#include "ChaseHunterAI.h"
#include "HunterCar.h"
#include "ObstacleManager.h"
#include "Config.h"

ChaseHunterAI::ChaseHunterAI()
    : m_reactionTimer(Config::HUNTER_REACTION_DELAY),
      m_laneCooldownTimer(0.0f) {}

void ChaseHunterAI::Update(class HunterCar& hunter,
                           const HunterAIContext& ctx, float dt) {
    // Timers
    if (m_reactionTimer > 0.0f) {
        m_reactionTimer -= dt;
        if (m_reactionTimer < 0.0f) m_reactionTimer = 0.0f;
    }
    if (m_laneCooldownTimer > 0.0f) {
        m_laneCooldownTimer -= dt;
        if (m_laneCooldownTimer < 0.0f) m_laneCooldownTimer = 0.0f;
    }

    // Always accelerate toward max speed
    hunter.SetAccelerate(true);
    hunter.SetBrake(false);

    int currentLane = hunter.GetCurrentLane();
    int preyLane = ctx.prey->GetCurrentLane();

    // Decide target lane
    int targetLane = currentLane;

    if (m_reactionTimer <= 0.0f && m_laneCooldownTimer <= 0.0f) {
        // Obstacle avoidance: if obstacle in own lane ahead, switch to free
        // adjacent lane
        if (ctx.obstacles->IsLaneBlocked(currentLane, hunter.GetPosition().z,
                                         Config::OBSTACLE_AVOID_DIST)) {
            int dir = (preyLane > currentLane) ? 1 : -1;
            if (dir == 0) dir = 1;
            int candidate = currentLane + dir;
            if (candidate < 0) candidate = 0;
            if (candidate > Config::LANE_COUNT - 1)
                candidate = Config::LANE_COUNT - 1;
            if (!ctx.obstacles->IsLaneBlocked(candidate, hunter.GetPosition().z,
                                              Config::OBSTACLE_AVOID_DIST)) {
                targetLane = candidate;
            } else {
                // Try the other adjacent lane
                int other = currentLane - dir;
                if (other < 0) other = 0;
                if (other > Config::LANE_COUNT - 1)
                    other = Config::LANE_COUNT - 1;
                if (!ctx.obstacles->IsLaneBlocked(other, hunter.GetPosition().z,
                                                  Config::OBSTACLE_AVOID_DIST)) {
                    targetLane = other;
                }
            }
        } else {
            // Otherwise target the prey's lane
            targetLane = preyLane;
        }
    }

    if (targetLane != currentLane && m_laneCooldownTimer <= 0.0f) {
        hunter.SetTargetLane(targetLane);
        m_laneCooldownTimer = Config::HUNTER_LANE_COOLDOWN;
    }
}
