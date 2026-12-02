#include "Portal.h"

#include <cmath>
#include "rlgl.h"
#include "VisualConfig.h"
#include "VisualDraw.h"

Portal::Portal()
    : m_lane(1), m_active(false), m_spinAngle(0.0f), m_bobOffset(0.0f) {
    m_position = {0.0f, Config::PORTAL_HOVER_Y, 0.0f};
}

void Portal::Setup(int lane, float z) {
    m_lane = lane;
    m_position.x = Config::LANE_CENTER_X[lane];
    m_position.y = Config::PORTAL_HOVER_Y;
    m_position.z = z;
    m_active = true;
    m_spinAngle = 0.0f;
    m_bobOffset = 0.0f;
}

BoundingBox Portal::GetBounds() const {
    Vector3 halfSize = {Config::PORTAL_TRIGGER_RADIUS,
                        Config::PORTAL_TRIGGER_RADIUS,
                        Config::PORTAL_TRIGGER_RADIUS};
    BoundingBox box;
    box.min = {m_position.x - halfSize.x, m_position.y - halfSize.y,
               m_position.z - halfSize.z};
    box.max = {m_position.x + halfSize.x, m_position.y + halfSize.y,
               m_position.z + halfSize.z};
    return box;
}

void Portal::Update(float dt) {
    if (!m_active) return;

    m_spinAngle += Config::PORTAL_SPIN_SPEED * dt;
    if (m_spinAngle > 360.0f) m_spinAngle -= 360.0f;

    m_bobOffset += dt * 3.0f;
    if (m_bobOffset > 6.283185f) m_bobOffset -= 6.283185f;

    m_position.y = Config::PORTAL_HOVER_Y +
                   std::sinf(m_bobOffset) * Config::KEY_BOB_HEIGHT;
}

void Portal::Draw(Config::Universe /*u*/) const {
    if (!m_active) return;

    // Blob shadow under the portal
    VisualDraw::DrawBlobShadow({m_position.x, 0.0f, m_position.z},
                               Config::PORTAL_TRIGGER_RADIUS * 0.8f, 140);

    // Spinning outer ring (cyan), flat 3D circle
    float haloY = m_position.y + Config::PORTAL_TRIGGER_RADIUS * 1.2f;
    float ringScale =
        1.0f + 0.3f * std::sinf(GetTime() * 3.0f);
    DrawCircle3D({m_position.x, haloY + 0.01f, m_position.z},
                 Config::PORTAL_TRIGGER_RADIUS * 0.9f * ringScale,
                 {0.0f, 1.0f, 0.0f}, 0.0f,
                 {0, 255, 255, 220});

    // Inner ring (brighter), counter-rotating visually via spin
    float innerY = m_position.y + Config::PORTAL_TRIGGER_RADIUS * 0.6f;
    DrawCircle3D({m_position.x, innerY + 0.01f, m_position.z},
                 Config::PORTAL_TRIGGER_RADIUS * 0.5f,
                 {0.0f, 1.0f, 0.0f}, m_spinAngle * 0.5f,
                 {180, 255, 255, 200});

    // Vertical beam (thin translucent box)
    float beamY = Config::PORTAL_HOVER_Y - Config::KEY_BOB_HEIGHT - 0.05f;
    float beamScale = 1.0f + 0.4f * std::sinf(GetTime() * 5.0f);
    DrawCube({m_position.x, beamY, m_position.z},
             Config::PORTAL_TRIGGER_RADIUS * 0.9f * beamScale,
             0.04f, Config::PORTAL_TRIGGER_RADIUS * 0.9f * beamScale,
             {0, 200, 255, 90});

    rlPushMatrix();
    rlTranslatef(m_position.x, m_position.y, m_position.z);
    rlRotatef(m_spinAngle, 0.0f, 1.0f, 0.0f);

    // Core: bright cyan box at center
    float coreSize = Config::PORTAL_TRIGGER_RADIUS * 0.35f;
    DrawCube({0.0f, 0.0f, 0.0f}, coreSize, coreSize, coreSize,
             {100, 255, 255, 255});

    rlPopMatrix();
}
