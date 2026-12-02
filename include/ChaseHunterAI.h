#pragma once

#include "IHunterAI.h"
#include "raylib.h"

// Chase hunter AI (Universe 1). Drives forward, targets prey's lane after
// reaction delay, avoids obstacles in own lane.
// Behaviour: Strategy pattern (implements IHunterAI), Polymorphism.
class ChaseHunterAI : public IHunterAI {
public:
    ChaseHunterAI();

    void Update(class HunterCar& hunter, const HunterAIContext& ctx,
                float dt) override;
    void ResetCooldown() override { m_laneCooldownTimer = 0.0f; }

private:
    float m_reactionTimer;
    float m_laneCooldownTimer;
};
