#pragma once

#include "Config.h"
#include "raylib.h"

class CameraController {
public:
    CameraController();
    void Update(const Vector3& targetPosition, float deltaTime, float speed);
    void SetFovOffset(float offset);  // temporary FOV change (degrees)
    Camera3D GetCamera() const { return m_camera; }

private:
    Camera3D m_camera;
    Vector3 m_currentPosition;
    float m_fovOffset;
};
