#include "KeyPickup.h"

#include <cmath>
#include "rlgl.h"
#include "VisualConfig.h"
#include "VisualDraw.h"

KeyPickup::KeyPickup()
    : m_lane(1), m_active(false), m_spinAngle(0.0f), m_bobOffset(0.0f) {
    m_position = {0.0f, Config::KEY_HOVER_Y, 0.0f};
}

void KeyPickup::Setup(int lane, float z) {
    m_lane = lane;
    m_position.x = Config::LANE_CENTER_X[lane];
    m_position.y = Config::KEY_HOVER_Y;
    m_position.z = z;
    m_active = true;
    m_spinAngle = 0.0f;
    m_bobOffset = 0.0f;
}

BoundingBox KeyPickup::GetBounds() const {
    Vector3 halfSize = {Config::KEY_PICKUP_RADIUS, Config::KEY_PICKUP_RADIUS,
                        Config::KEY_PICKUP_RADIUS};
    BoundingBox box;
    box.min = {m_position.x - halfSize.x, m_position.y - halfSize.y,
               m_position.z - halfSize.z};
    box.max = {m_position.x + halfSize.x, m_position.y + halfSize.y,
               m_position.z + halfSize.z};
    return box;
}

void KeyPickup::Update(float dt) {
    if (!m_active) return;

    m_spinAngle += Config::KEY_SPIN_SPEED * dt;
    if (m_spinAngle > 360.0f) m_spinAngle -= 360.0f;

    m_bobOffset += dt * 3.0f;
    if (m_bobOffset > 6.283185f) m_bobOffset -= 6.283185f;

    m_position.y = Config::KEY_HOVER_Y +
                   std::sinf(m_bobOffset) * Config::KEY_BOB_HEIGHT;
}

void KeyPickup::Draw(Config::Universe /*u*/) const {
    if (!m_active) return;

    // Blob shadow under the key (Y = 0.02, same style as cars)
    VisualDraw::DrawBlobShadow({m_position.x, 0.0f, m_position.z},
                               Config::KEY_PICKUP_RADIUS * 0.8f, 120);

    // Rotating halo ring above the key (draw as flat 3D circle)
    float haloY = m_position.y + Config::KEY_PICKUP_RADIUS * 1.2f;
    float haloScale = 1.0f + 0.3f * std::sinf(GetTime() * 4.0f);
    DrawCircle3D({m_position.x, haloY + 0.01f, m_position.z},
                 Config::KEY_PICKUP_RADIUS * 0.6f * haloScale,
                 {0.0f, 1.0f, 0.0f}, 0.0f, VisualConfig::Key::Halo);

    // Vertical light beam (thin translucent box) visible from far away
    float beamY = Config::KEY_HOVER_Y - Config::KEY_BOB_HEIGHT - 0.05f;
    float beamScale = 1.0f + 0.4f * std::sinf(GetTime() * 6.0f);
    DrawCube({m_position.x, beamY, m_position.z},
             Config::KEY_PICKUP_RADIUS * 0.9f * beamScale,
             0.04f, Config::KEY_PICKUP_RADIUS * 0.9f * beamScale,
             VisualConfig::Key::Beam);

    rlPushMatrix();
    rlTranslatef(m_position.x, m_position.y, m_position.z);
    rlRotatef(m_spinAngle, 0.0f, 1.0f, 0.0f);

    // Key bit (the toothed part) - gold boxes
    float bitSize = 0.4f;
    DrawCube({0.0f, 0.0f, 0.0f}, bitSize * 1.5f, bitSize * 1.2f,
             bitSize * 1.5f, VisualConfig::Key::Gold);
    DrawCube({0.0f, 0.0f, 0.0f}, bitSize * 0.9f, bitSize * 0.7f,
             bitSize * 0.9f, VisualConfig::Key::GoldDark);

    // Key blade (the long shaft)
    DrawCube({0.0f, 0.0f, -0.6f}, bitSize * 0.6f, bitSize * 0.6f,
             bitSize * 1.2f, VisualConfig::Key::GoldDark);

    // Key bow (the ring at top you hold) - thin vertical cylinder
    DrawCylinder({0.0f, bitSize * 0.9f, -0.6f}, bitSize * 0.3f,
                 bitSize * 0.3f, bitSize * 0.8f, 12,
                 VisualConfig::Key::Gold);

    rlPopMatrix();
}
