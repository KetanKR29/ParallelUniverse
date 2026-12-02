#pragma once

#include "IUniverse.h"
#include "ReactiveHunterAI.h"

// Universe 2: Reactive/shooting mode. Hunter leads ahead; fires projectiles
// backward; prey has HP. Ends when HP <= 0.
// Behaviour: Polymorphism (implements IUniverse), Strategy (uses
// ReactiveHunterAI).
class Universe2 : public IUniverse {
public:
    Universe2();
    ~Universe2() override = default;

    void Enter(UniverseContext& ctx) override;
    void Update(float dt, UniverseContext& ctx) override;
    void Exit(UniverseContext& ctx) override;
    void Draw3D(Config::Universe u) const override;
    Config::Universe GetUniverse() const override {
        return Config::Universe::TWO;
    }

private:
    ReactiveHunterAI m_reactiveAI;
    bool m_entered;
};
