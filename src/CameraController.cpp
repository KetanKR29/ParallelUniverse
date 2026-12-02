#include "CameraController.h"

#include <cmath>
#include "VisualConfig.h"

CameraController::CameraController() {
    m_camera = {0};
    m_camera.fovy = Config::BASE_FOV;
    m_camera.projection = CAMERA_PERSPECTIVE;
    m_currentPosition = {0.0f, 0.0f, 0.0f};
    m_fovOffset = 0.0f;

    // Screen shake
    m_shakeTimer = 0.0f;
    m_shakeDuration = 0.0f;
    m_shakeStrength = 0.0f;
    m_shakeFrequency = VisualConfig::ShakeFrequency;
    m_shakeAccum = 0.0f;
}

void CameraController::SetFovOffset(float offset) {
    m_fovOffset = offset;
}

void CameraController::TriggerShake(float strength, float duration) {
    // Retrigger: if already shaking, keep the longer/sh stronger effect
    if (duration > m_shakeTimer) {
        m_shakeTimer = duration;
        m_shakeDuration = duration;
    }
    if (strength > m_shakeStrength) {
        m_shakeStrength = strength;
    }
    m_shakeAccum = 0.0f;
}

void CameraController::Update(const Vector3& targetPosition, float deltaTime,
                              float speed) {
    Vector3 idealPosition = {
        targetPosition.x,
        targetPosition.y + Config::CAMERA_OFFSET_Y,
        targetPosition.z + Config::CAMERA_OFFSET_Z,
    };

    Vector3 lookTarget = {
        targetPosition.x,
        targetPosition.y,
        targetPosition.z + Config::CAMERA_LOOK_AHEAD_Z,
    };

    // Smooth frame-time based lerp
    float t = Config::CAMERA_LERP_SPEED * deltaTime;
    if (t > 1.0f) t = 1.0f;
    m_currentPosition.x = m_currentPosition.x +
        (idealPosition.x - m_currentPosition.x) * t;
    m_currentPosition.y = m_currentPosition.y +
        (idealPosition.y - m_currentPosition.y) * t;
    m_currentPosition.z = m_currentPosition.z +
        (idealPosition.z - m_currentPosition.z) * t;

    // Apply screen shake (decaying sinusoidal jitter on position + target)
    Vector3 shakeOffset = {0.0f, 0.0f, 0.0f};
    if (m_shakeTimer > 0.0f) {
        m_shakeTimer -= deltaTime;
        if (m_shakeTimer < 0.0f) m_shakeTimer = 0.0f;

        float progress = (m_shakeDuration > 0.0f)
            ? (1.0f - m_shakeTimer / m_shakeDuration)
            : 1.0f;
        if (progress > 1.0f) progress = 1.0f;

        m_shakeAccum += deltaTime * m_shakeFrequency * 6.283185f;
        float intensity = (1.0f - progress) * m_shakeStrength;

        shakeOffset.x = std::cosf(m_shakeAccum * 0.7f) * intensity * 0.5f;
        shakeOffset.y = std::sinf(m_shakeAccum) * intensity;
        shakeOffset.z = std::sinf(m_shakeAccum * 1.3f) * intensity * 0.3f;
    }

    m_camera.position = m_currentPosition;
    m_camera.position.x += shakeOffset.x;
    m_camera.position.y += shakeOffset.y;
    m_camera.position.z += shakeOffset.z;
    m_camera.target = lookTarget;
    m_camera.target.x += shakeOffset.x;
    m_camera.target.y += shakeOffset.y;
    m_camera.target.z += shakeOffset.z;
    m_camera.up = {0.0f, 1.0f, 0.0f};

    // FOV scales with speed
    float fovLerp = speed / Config::MAX_SPEED;
    if (fovLerp > 1.0f) fovLerp = 1.0f;
    m_camera.fovy =
        Config::BASE_FOV + (Config::MAX_FOV - Config::BASE_FOV) * fovLerp +
        m_fovOffset;
    // Clear the one-frame pulse
    m_fovOffset = 0.0f;
}
