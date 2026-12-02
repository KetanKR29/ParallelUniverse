#include "CameraController.h"

CameraController::CameraController() {
    m_camera = {0};
    m_camera.fovy = Config::BASE_FOV;
    m_camera.projection = CAMERA_PERSPECTIVE;
    m_currentPosition = {0.0f, 0.0f, 0.0f};
    m_fovOffset = 0.0f;
}

void CameraController::SetFovOffset(float offset) {
    m_fovOffset = offset;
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

    m_camera.position = m_currentPosition;
    m_camera.target = lookTarget;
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
