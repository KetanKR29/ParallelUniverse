#pragma once

#include "Car.h"

// Prey car (player-controlled). Derives from Car.
// Behaviour: Inheritance (from Car), Polymorphism (overrides Draw).
class PreyCar : public Car {
public:
    PreyCar();
    ~PreyCar() override = default;

    void Draw(Config::Universe u) const override;
};
