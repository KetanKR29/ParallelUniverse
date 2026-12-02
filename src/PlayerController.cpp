#include "PlayerController.h"

PlayerController::PlayerController()
    : m_accelerate(false), m_brake(false), m_laneChangeDir(0) {}

void PlayerController::ReadInput() {
    m_accelerate = IsKeyDown(KEY_UP) || IsKeyDown(KEY_W);
    m_brake = IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S);
    m_laneChangeDir = 0;

    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) {
        m_laneChangeDir = -1;
    } else if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) {
        m_laneChangeDir = +1;
    }
}

void PlayerController::ApplyToCar(Car& prey) {
    prey.SetAccelerate(m_accelerate);
    prey.SetBrake(m_brake);

    if (m_laneChangeDir != 0) {
        int currentLane = prey.GetCurrentLane();
        int targetLane = currentLane + m_laneChangeDir;
        if (targetLane < 0) targetLane = 0;
        if (targetLane > Config::LANE_COUNT - 1) targetLane = Config::LANE_COUNT - 1;
        prey.SetTargetLane(targetLane);
    }
}
