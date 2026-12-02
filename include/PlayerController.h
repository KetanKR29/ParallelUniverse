#pragma once

#include "Car.h"
#include "raylib.h"

class PlayerController {
public:
    PlayerController();
    void ReadInput();
    void ApplyToCar(Car& prey);
    bool IsBraking() const { return m_brake; }
    bool IsAccelerating() const { return m_accelerate; }

private:
    bool m_accelerate;
    bool m_brake;
    int m_laneChangeDir;
};
