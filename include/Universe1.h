#pragma once

#include "IUniverse.h"
#include "ChaseHunterAI.h"

// Universe 1: Chase mode. Hunter chases prey from behind; catch within
// CATCH_DISTANCE ends the game. No weapons/projectiles.
// Behaviour: Polymorphism (implements IUniverse), Strategy (uses
// ChaseHunterAI).
class Universe1 : public IUniverse {
public:
    Universe1();
    ~Universe1() override = default;

    void Enter(UniverseContext& ctx) override;
    void Update(float dt, UniverseContext& ctx) override;
    void Exit(UniverseContext& ctx) override;
    void Draw3D(Config::Universe u) const override;
    Config::Universe GetUniverse() const override {
        return Config::Universe::ONE;
    }

private:
    ChaseHunterAI m_chaseAI;
    bool m_entered;
};
