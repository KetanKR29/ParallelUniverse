#include "ReactiveHunterAI.h"
#include "HunterCar.h"
#include "CarList.h"
#include "ReactionSystem.h"
#include "ObstacleManager.h"
#include "WeaponSystem.h"
#include "Config.h"

#include <cstdlib>
#include <ctime>
#include <cmath>

ReactiveHunterAI::ReactiveHunterAI()
    : m_laneCooldownTimer(0.0f), m_time(0.0f),
      m_spawnGraceTimer(3.0f),
      m_fireTargetLane(1) {}

int ReactiveHunterAI::DecideTargetLane(int preyLane, int currentLane,
                                       int /*hunterLane*/) {
    // Respect cooldown handled by caller.
    float r = static_cast<float>(std::rand()) / RAND_MAX;
    if (r < Config::U2_MISTAKE_CHANCE) {
        // Wrong lane: pick a random adjacent lane other than the prey's lane
        int dir = (std::rand() % 2 == 0) ? -1 : 1;
        int wrong = preyLane + dir;
        if (wrong < 0) wrong = 0;
        if (wrong > Config::LANE_COUNT - 1) wrong = Config::LANE_COUNT - 1;
        // Ensure it's different from prey's lane if possible
        if (Config::LANE_COUNT > 1 && wrong == preyLane) {
            wrong = (preyLane + 1) % Config::LANE_COUNT;
        }
        return wrong;
    }
    return preyLane;
}

void ReactiveHunterAI::Update(class HunterCar& hunter,
                              const HunterAIContext& ctx, float dt) {
    m_time += dt;

    // Cooldown timer
    if (m_laneCooldownTimer > 0.0f) {
        m_laneCooldownTimer -= dt;
        if (m_laneCooldownTimer < 0.0f) m_laneCooldownTimer = 0.0f;
    }

    // Walk the car list to find the hunter node, then its prey (next node).
    class Car* prey = nullptr;
    class CarNode* node = ctx.carList->Head();
    while (node != nullptr) {
        if (node->car == &hunter) {
            if (node->next != nullptr) {
                prey = node->next->car;
            }
            break;
        }
        node = node->next;
    }

    // Process released reaction events -> decide target lane (movement)
    int releasedLane = -1;
    while (ctx.reactionSystem->PopReleasedEvent(releasedLane)) {
        if (m_laneCooldownTimer <= 0.0f && prey != nullptr) {
            int targetLane = DecideTargetLane(releasedLane,
                                              hunter.GetCurrentLane(),
                                              hunter.GetCurrentLane());
            // Obstacle avoidance: if chosen lane blocked, try adjacent free
            // lane
            if (ctx.obstacles->IsLaneBlocked(targetLane,
                                             hunter.GetPosition().z,
                                             Config::OBSTACLE_AVOID_DIST)) {
                int alt1 = (targetLane + 1) % Config::LANE_COUNT;
                int alt2 = (targetLane + Config::LANE_COUNT - 1) %
                           Config::LANE_COUNT;
                if (!ctx.obstacles->IsLaneBlocked(
                        alt1, hunter.GetPosition().z,
                        Config::OBSTACLE_AVOID_DIST)) {
                    targetLane = alt1;
                } else if (!ctx.obstacles->IsLaneBlocked(
                             alt2, hunter.GetPosition().z,
                             Config::OBSTACLE_AVOID_DIST)) {
                    targetLane = alt2;
                }
            }
            hunter.SetTargetLane(targetLane);
            m_laneCooldownTimer = Config::U2_LANE_COOLDOWN;
        }
    }

    // Obstacle avoidance in hunter's own lane (instant reaction, respects
    // cooldown)
    if (prey != nullptr && m_laneCooldownTimer <= 0.0f &&
        ctx.obstacles->IsLaneBlocked(hunter.GetCurrentLane(),
                                     hunter.GetPosition().z,
                                     Config::OBSTACLE_AVOID_DIST)) {
        int cur = hunter.GetCurrentLane();
        int alt1 = (cur + 1) % Config::LANE_COUNT;
        int alt2 = (cur + Config::LANE_COUNT - 1) % Config::LANE_COUNT;
        if (!ctx.obstacles->IsLaneBlocked(alt1, hunter.GetPosition().z,
                                          Config::OBSTACLE_AVOID_DIST)) {
            hunter.SetTargetLane(alt1);
            m_laneCooldownTimer = Config::U2_LANE_COOLDOWN;
        } else if (!ctx.obstacles->IsLaneBlocked(
                       alt2, hunter.GetPosition().z,
                       Config::OBSTACLE_AVOID_DIST)) {
            hunter.SetTargetLane(alt2);
            m_laneCooldownTimer = Config::U2_LANE_COOLDOWN;
        }
    }

    // ---- Firing target lane decision ----
    // Rule: fire along hunter's CURRENT lane, plus aim at the prey's lane
    // with the existing reaction delay. This makes shots predictable and
    // dodgeable.
    if (m_laneCooldownTimer <= 0.0f && prey != nullptr) {
        // When a reaction event has been processed, the fire target follows
        // the prey's lane (with delay already applied by ReactionSystem).
        // Otherwise, default to hunter's current lane.
        // We set fire target to hunter's lane by default each frame; if a
        // reaction event just released, it switches to prey's lane.
        // Since we can't easily detect "just released" here, we use a
        // simple rule: fire at hunter's lane most of the time, but when a
        // reaction event just fired, switch to prey's lane.
        // For simplicity and predictability: fire at hunter's current lane.
        // The reaction-delayed targeting is implicit: the hunter's lane
        // changes after a reaction delay, so fire follows the hunter.
        m_fireTargetLane = hunter.GetCurrentLane();
    }

    // ---- Difficulty ramp ----
    // Every 100 m travelled, fire interval shrinks and hunter speed grows.
    float distanceTravelled = (ctx.distanceTravelled != nullptr)
                                  ? *ctx.distanceTravelled
                                  : 0.0f;
    int rampSteps = static_cast<int>(distanceTravelled / 100.0f);
    float difficultyRamp = rampSteps * Config::U2_DIFFICULTY_RAMP;
    if (difficultyRamp > 1.0f) difficultyRamp = 1.0f;

    // Hunter speed: tracks the prey's current speed so the lead distance
    // stays roughly constant instead of drifting out of view. The hunter runs
    // slightly slower (bias) so the player slowly closes in, and a one-sided
    // gap correction drags him back if he ends up too far ahead (e.g. the
    // player braked). If the prey is too close, no correction is applied so
    // the player can still creep up on the hunter.
    float preySpeed = ctx.prey->GetSpeed();
    // Forward is -Z: gap = prey.z - hunter.z is positive when the hunter is
    // ahead of the prey.
    float gap = ctx.prey->GetPosition().z - hunter.GetPosition().z;
    float gapError = Config::U2_HUNTER_LEAD - gap;

    float variation = Config::U2_HUNTER_SPEED_VARIATION * std::sinf(m_time * 2.0f);
    float speedRamp = rampSteps * 0.3f; // +0.3 u/s per 100m

    float targetMaxSpeed = preySpeed + Config::U2_HUNTER_SPEED_BIAS + variation +
                           speedRamp;
    if (gapError < 0.0f) {
        // Hunter too far ahead: slow down proportionally so he stays visible.
        targetMaxSpeed += gapError * Config::U2_GAP_SPEED_GAIN;
    }
    if (targetMaxSpeed < 25.0f) targetMaxSpeed = 25.0f;
    if (targetMaxSpeed > Config::MAX_SPEED) targetMaxSpeed = Config::MAX_SPEED;
    hunter.SetMovementParams(targetMaxSpeed, Config::U2_HUNTER_ACCEL,
                             Config::U2_LANE_SPEED);
    if (hunter.GetSpeed() > targetMaxSpeed + 0.5f) {
        // Overshot the target speed: brake instead of accelerating.
        hunter.SetAccelerate(false);
        hunter.SetBrake(true);
    } else {
        hunter.SetAccelerate(true);
        hunter.SetBrake(false);
    }

    // Spawn grace: don't fire for the first few seconds after entering U2,
    // so the player has time to react and dodge.
    if (m_spawnGraceTimer > 0.0f) {
        m_spawnGraceTimer -= dt;
        if (m_spawnGraceTimer < 0.0f) m_spawnGraceTimer = 0.0f;
    }

    // ---- Weapon: continuous fire ----
    // Fire at m_fireTargetLane (hunter's lane by default, prey's lane after
    // reaction delay). WeaponSystem handles interval, burst, and ramp.
    // No firing during spawn grace.
    if (m_spawnGraceTimer <= 0.0f) {
        ctx.weaponSystem->Update(dt, hunter.GetPosition(),
                                 hunter.GetCurrentLane(), m_fireTargetLane,
                                 difficultyRamp);
    }
}
