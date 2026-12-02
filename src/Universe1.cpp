#include "Universe1.h"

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
#include "VisualConfig.h"

Universe1::Universe1() : m_entered(false) {}

void Universe1::Enter(UniverseContext& ctx) {
    m_entered = true;
    // Place hunter behind prey
    float hunterZ = ctx.prey->GetPosition().z + Config::HUNTER_START_GAP;
    ctx.hunter->SetPosition(Config::LANE_CENTER_X[1],
                            Config::CAR_HEIGHT * 0.5f, hunterZ);
    ctx.hunter->SetMovementParams(Config::HUNTER_MAX_SPEED,
                                  Config::HUNTER_ACCEL,
                                  Config::HUNTER_LANE_SPEED);
    ctx.hunter->SetTargetLane(1);
    ctx.hunter->SetSpeed(ctx.prey->GetSpeed());
    ctx.hunter->ResetHP();
}

void Universe1::Update(float dt, UniverseContext& ctx) {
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

    // Hunter AI (chase strategy)
    HunterAIContext aiCtx;
    aiCtx.prey = ctx.prey;
    aiCtx.carList = ctx.carList;
    aiCtx.reactionSystem = ctx.reactionSystem;
    aiCtx.obstacles = ctx.obstacles;
    aiCtx.weaponSystem = ctx.weaponSystem;
    aiCtx.distanceTravelled = ctx.distanceTravelled;
    m_chaseAI.Update(*ctx.hunter, aiCtx, dt);

    ctx.hunter->Update(dt);

    // Track / obstacles / camera follow the prey
    ctx.track->Update(ctx.prey->GetPosition().z);
    ctx.obstacles->Update(ctx.prey->GetPosition().z, dt);
    ctx.camera->Update(ctx.prey->GetPosition(), dt, ctx.prey->GetSpeed());

    // ---- Collisions ----
    BoundingBox preyBounds = ctx.prey->GetBounds();
    BoundingBox hunterBounds = ctx.hunter->GetBounds();

    // Prey vs obstacles: hit + damage
    const auto& obsData1 = ctx.obstacles->GetObstacles().Data();
    for (const auto& obs : obsData1) {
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
    for (const auto& obs : obsData1) {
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

    // ---- Catch check (Universe 1) ----
    float zGap = ctx.hunter->GetPosition().z - ctx.prey->GetPosition().z;
    if (zGap <= Config::CATCH_DISTANCE &&
        ctx.hunter->GetCurrentLane() == ctx.prey->GetCurrentLane()) {
        *ctx.state = Config::GameState::GAME_OVER;
        ctx.audio->StopEngineLoop();
        ctx.audio->PlayGameOverSting();
        ctx.camera->TriggerShake(
            VisualConfig::ShakeStrength * 2.0f,
            VisualConfig::ShakeDuration * 2.0f);
    }
}

void Universe1::Exit(UniverseContext& /*ctx*/) {
    m_entered = false;
}

void Universe1::Draw3D(Config::Universe /*u*/) const {
    // Universe 1 has no weapon/projectiles to draw beyond common entities
}
