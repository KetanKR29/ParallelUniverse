#pragma once

#include "IHunterAI.h"
#include "raylib.h"

// Reactive hunter AI (Universe 2). Reacts to prey lane changes after a
// reaction delay, sometimes picks wrong lane, fires weapon projectiles.
// Behaviour: Strategy pattern (implements IHunterAI), Polymorphism.
class ReactiveHunterAI : public IHunterAI {
public:
    ReactiveHunterAI();

    void Update(class HunterCar& hunter, const HunterAIContext& ctx,
                float dt) override;
    void ResetCooldown() override { m_laneCooldownTimer = 0.0f; }

private:
    float m_laneCooldownTimer;
    float m_time;
    float m_spawnGraceTimer;  // seconds of grace before first shot
    int m_fireTargetLane;  // lane to fire at (hunter's lane or prey's lane)

    // Decide target lane from a released reaction event (prey's lane).
    int DecideTargetLane(int preyLane, int currentLane, int hunterLane);
};
