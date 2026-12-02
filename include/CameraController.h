#pragma once

#include "Config.h"
#include "raylib.h"

class CameraController {
public:
    CameraController();
    void Update(const Vector3& targetPosition, float deltaTime, float speed);
    void SetFovOffset(float offset);  // temporary FOV change (degrees)

    // Trigger a screen shake (world units, seconds).
    void TriggerShake(float strength, float duration);

    Camera3D GetCamera() const { return m_camera; }

private:
    Camera3D m_camera;
    Vector3 m_currentPosition;
    float m_fovOffset;

    // Screen shake state
    float m_shakeTimer;       // counts down; >0 means active
    float m_shakeDuration;    // original duration, for decay calc
    float m_shakeStrength;    // current strength (world units)
    float m_shakeFrequency;   // oscillations per second
    float m_shakeAccum;       // for sinusoidal jitter
};
