#include "Universe2.h"

#include "HunterCar.h"
#include "PreyCar.h"
#include "PlayerController.h"
#include "KeySystem.h"
#include "AudioManager.h"
#include "Track.h"
#include "ObstacleManager.h"
#include "CameraController.h"
#include "Collision.h"
#include "Config.h"
#include "WeaponSystem.h"
#include "ParticleSystem.h"
#include "VisualConfig.h"

Universe2::Universe2() : m_entered(false) {}

void Universe2::Enter(UniverseContext& ctx) {
    m_entered = true;
    // Place hunter ahead of prey (prey.z - U2_HUNTER_LEAD)
    int hunterLane = ctx.prey->GetCurrentLane();
    float hunterZ = ctx.prey->GetPosition().z - Config::U2_HUNTER_LEAD;

    // Find a lane free of obstacles at the hunter's position
    const auto& obsList = ctx.obstacles->GetObstacles();
    bool laneBlocked = false;
    for (const auto& obs : obsList.Data()) {
        if (!obs.IsActive()) continue;
        if (obs.GetLane() != hunterLane) continue;
        float obsZ = obs.GetPosition().z;
        if (obsZ < hunterZ && (hunterZ - obsZ) < 10.0f) {
            laneBlocked = true;
            break;
        }
    }
    if (laneBlocked) {
        int alt1 = (hunterLane + 1) % Config::LANE_COUNT;
        int alt2 = (hunterLane + Config::LANE_COUNT - 1) % Config::LANE_COUNT;
        bool alt1Blocked = false, alt2Blocked = false;
        for (const auto& obs : obsList.Data()) {
            if (!obs.IsActive()) continue;
            if (obs.GetLane() == alt1) {
                float obsZ = obs.GetPosition().z;
                if (obsZ < hunterZ && (hunterZ - obsZ) < 10.0f)
                    alt1Blocked = true;
            }
            if (obs.GetLane() == alt2) {
                float obsZ = obs.GetPosition().z;
                if (obsZ < hunterZ && (hunterZ - obsZ) < 10.0f)
                    alt2Blocked = true;
            }
        }
        if (!alt1Blocked) hunterLane = alt1;
        else if (!alt2Blocked) hunterLane = alt2;
    }

    ctx.hunter->SetPosition(Config::LANE_CENTER_X[hunterLane],
                            Config::CAR_HEIGHT * 0.5f, hunterZ);
    ctx.hunter->SetMovementParams(Config::U2_HUNTER_SPEED,
                                  Config::U2_HUNTER_ACCEL,
                                  Config::U2_LANE_SPEED);
    ctx.hunter->SetSpeed(ctx.prey->GetSpeed());
    ctx.hunter->ResetHP();
    ctx.hunter->SetTargetLane(hunterLane);

    // Clear weapon
    ctx.weaponSystem->Reset();
}

void Universe2::Update(float dt, UniverseContext& ctx) {
    // Countdowns
    if (*ctx.lockedMessageTimer > 0.0f)
        *ctx.lockedMessageTimer -= dt;

    // Input -> prey
    ctx.player->ReadInput();
    ctx.player->ApplyToCar(*ctx.prey);

    ctx.prey->Update(dt);
    *ctx.distanceTravelled = -ctx.prey->GetPosition().z;

    // Key system update/collect
    ctx.keySystem->Update(ctx.prey->GetPosition().z,
                          *ctx.distanceTravelled, dt, *ctx.obstacles);
    if (ctx.keySystem->IsKeyActive() &&
        ctx.keySystem->TryCollect(ctx.prey->GetPosition())) {
        ctx.audio->PlayKeyPickup();
    }

    // Hunter AI (reactive strategy, includes weapon update)
    HunterAIContext aiCtx;
    aiCtx.prey = ctx.prey;
    aiCtx.carList = ctx.carList;
    aiCtx.reactionSystem = ctx.reactionSystem;
    aiCtx.obstacles = ctx.obstacles;
    aiCtx.weaponSystem = ctx.weaponSystem;
    aiCtx.distanceTravelled = ctx.distanceTravelled;
    m_reactiveAI.Update(*ctx.hunter, aiCtx, dt);

    ctx.hunter->Update(dt);

    // Track / obstacles / camera follow the prey
    ctx.track->Update(ctx.prey->GetPosition().z);
    ctx.obstacles->Update(ctx.prey->GetPosition().z, dt);
    ctx.camera->Update(ctx.prey->GetPosition(), dt, ctx.prey->GetSpeed());

    // ---- Collisions ----
    BoundingBox preyBounds = ctx.prey->GetBounds();
    BoundingBox hunterBounds = ctx.hunter->GetBounds();

    // Prey vs obstacles: hit + damage + lose 1 HP
    const auto& obsData2 = ctx.obstacles->GetObstacles().Data();
    for (const auto& obs : obsData2) {
        if (!obs.IsActive()) continue;
        if (Collision::CheckBoxes(preyBounds, obs.GetBounds())) {
            if (!ctx.prey->IsInvulnerable()) {
                ctx.prey->Hit();
                ctx.prey->TakeDamage(Config::PROJECTILE_DAMAGE);
                ctx.audio->PlayObstacleCrash();
                ctx.camera->TriggerShake(
                    VisualConfig::ShakeStrength,
                    VisualConfig::ShakeDuration);
            }
        }
    }

    // Hunter vs obstacles
    for (const auto& obs : obsData2) {
        if (!obs.IsActive()) continue;
        if (Collision::CheckBoxes(hunterBounds, obs.GetBounds())) {
            if (!ctx.hunter->IsInvulnerable()) {
                ctx.hunter->Hit();
                ctx.camera->TriggerShake(
                    VisualConfig::ShakeStrength * 0.5f,
                    VisualConfig::ShakeDuration * 0.5f);
            }
        }
    }

    // Prey vs projectiles (Universe 2 only)
    for (auto& proj : ctx.weaponSystem->GetProjectilesMutable()) {
        if (!proj.IsAlive()) continue;
        if (Collision::CheckBoxes(preyBounds, proj.GetBounds())) {
            if (!ctx.prey->IsInvulnerable()) {
                ctx.prey->TakeDamage(Config::PROJECTILE_DAMAGE);
                ctx.prey->SetSpeed(ctx.prey->GetSpeed() *
                                   Config::PROJECTILE_SPEED_FACTOR);
                if (ctx.prey->GetSpeed() < Config::MIN_SPEED)
                    ctx.prey->SetSpeed(Config::MIN_SPEED);
                ctx.camera->TriggerShake(
                    VisualConfig::ShakeStrength,
                    VisualConfig::ShakeDuration);
            }
            proj.Kill();
            proj.MarkKilled();
            ctx.audio->PlayProjectileHit();
            // Impact flash at hit position
            ctx.weaponSystem->SpawnImpact(proj.GetPosition(),
                                          Config::Universe::TWO);
        }
    }

    // Prey vs hunter rear collision: REMOVED in Universe 2.
    // The follow limiter prevents the prey from ever touching the hunter,
    // so rear-collision damage does not apply in U2. (Kept for Universe 1.)

    // ---- State checks ----
    // Universe 2 game over is ONLY triggered by HP <= 0 (projectile/obstacle
    // damage). The hunter being ahead (negative Z gap) is EXPECTED behaviour
    // in U2 and must NEVER trigger game over here. Catch-based game over is
    // exclusive to Universe 1 (Universe1.cpp).
    if (ctx.prey->GetHP() <= 0) {
        *ctx.state = Config::GameState::GAME_OVER;
        ctx.audio->StopEngineLoop();
        ctx.audio->PlayGameOverSting();
        ctx.camera->TriggerShake(
            VisualConfig::ShakeStrength * 2.0f,
            VisualConfig::ShakeDuration * 2.0f);
    }
}

void Universe2::Exit(UniverseContext& ctx) {
    m_entered = false;
    // Clear projectiles on exit
    ctx.weaponSystem->Reset();
}

void Universe2::Draw3D(Config::Universe /*u*/) const {
    // No extra 3D beyond common entities
}
