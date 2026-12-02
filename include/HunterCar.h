#pragma once

#include "Car.h"
#include <memory>

// Forward declaration
class IHunterAI;

// Hunter car (AI-controlled). Derives from Car.
// Holds a strategy (IHunterAI) that can be swapped on universe switch.
// Behaviour: Inheritance (from Car), Composition (holds unique_ptr<IHunterAI>),
//            Polymorphism (overrides Draw, AI strategy via Strategy pattern).
class HunterCar : public Car {
public:
    HunterCar();
    ~HunterCar() override = default;

    void SetAI(std::unique_ptr<IHunterAI> ai);
    IHunterAI* GetAI() const { return m_ai.get(); }

    void Draw(Config::Universe u) const override;

private:
    std::unique_ptr<IHunterAI> m_ai;
};
