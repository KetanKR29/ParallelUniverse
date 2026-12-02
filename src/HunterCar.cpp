#include "HunterCar.h"
#include "IHunterAI.h"

#include <cmath>

#include "rlgl.h"
#include "VisualConfig.h"
#include "VisualDraw.h"

namespace {

float Clamp01(float v) {
    if (v < 0.0f) return 0.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

} // namespace

HunterCar::HunterCar()
    : Car(Config::MAX_SPEED, Config::ACCELERATION,
          Config::LANE_CHANGE_SPEED, Config::PREY_MAX_HP) {
    m_colour = Config::HUNTER_COLOUR;
}

void HunterCar::SetAI(std::unique_ptr<IHunterAI> ai) {
    m_ai = std::move(ai);
}

void HunterCar::Draw(Config::Universe u) const {
    float bodyY = Config::CAR_HEIGHT * 0.5f + m_suspensionOffset;

    // Hunter is red/black. Flash when invulnerable.
    Color bodyColour = Config::HUNTER_COLOUR;
    if (m_hitTimer > 0.0f) {
        int flash = static_cast<int>(GetTime() * 20.0f) % 2;
        bodyColour = flash ? ColorAlpha(bodyColour, 0.5f) : bodyColour;
    }

    Color black = {30, 30, 35, 255};

    float targetYaw = 0.0f;
    float targetRoll = 0.0f;
    float targetPitch = 0.0f;
    if (m_currentLane != m_targetLane) {
        int dir = (m_targetLane > m_currentLane) ? 1 : -1;
        targetYaw = dir * Config::MAX_YAW_DEG;
        targetRoll = dir * Config::MAX_ROLL_DEG;
    }
    // Pitch: nose dive on brake, rear squat on accelerate (visual only)
    if (m_brake) targetPitch = -Config::MAX_PITCH_DEG;
    else if (m_accelerate) targetPitch = Config::MAX_PITCH_DEG * 0.5f;
    float tiltLerp = 6.0f * GetFrameTime();
    if (tiltLerp > 1.0f) tiltLerp = 1.0f;
    float yaw = m_yaw + (targetYaw - m_yaw) * tiltLerp;
    float roll = m_roll + (targetRoll - m_roll) * tiltLerp;
    float pitch = m_pitch + (targetPitch - m_pitch) * tiltLerp;

    rlPushMatrix();
    rlTranslatef(m_position.x, bodyY, m_position.z);
    rlRotatef(yaw, 0.0f, 1.0f, 0.0f);
    rlRotatef(roll + pitch, 1.0f, 0.0f, 0.0f);

    // Blob shadow
    VisualDraw::DrawBlobShadow({m_position.x, 0.0f, m_position.z},
                               VisualConfig::Car::ShadowRadius, 140);

    // ---- Body: red/black two-tone ----
    Color top = bodyColour;
    Color side = {static_cast<unsigned char>(bodyColour.r * 0.6f),
                  static_cast<unsigned char>(bodyColour.g * 0.6f),
                  static_cast<unsigned char>(bodyColour.b * 0.6f), 255};
    Color front = {static_cast<unsigned char>(bodyColour.r * 0.4f),
                   static_cast<unsigned char>(bodyColour.g * 0.4f),
                   static_cast<unsigned char>(bodyColour.b * 0.4f), 255};

    // Main body (red)
    VisualDraw::DrawShadedBox(
        {0.0f, Config::CAR_HEIGHT * 0.4f, 0.0f},
        {Config::CAR_WIDTH * 0.95f, Config::CAR_HEIGHT * 0.6f,
         Config::CAR_LENGTH * 0.9f},
        top, side, front);
    // Lower black skirt
    VisualDraw::DrawShadedBox(
        {0.0f, Config::CAR_HEIGHT * 0.1f, 0.0f},
        {Config::CAR_WIDTH, Config::CAR_HEIGHT * 0.3f, Config::CAR_LENGTH},
        black, black, black);

    // ---- Cabin: black box on top ----
    float cabinY = Config::CAR_HEIGHT * 0.95f;
    DrawCube({0.0f, cabinY, 0.0f}, Config::CAR_WIDTH * 0.6f,
             Config::CAR_HEIGHT * 0.5f, Config::CAR_LENGTH * 0.6f,
             Config::CABIN_COLOUR);
    // Roof black strip
    DrawCube({0.0f, cabinY + Config::CAR_HEIGHT * 0.3f, 0.0f},
             Config::CAR_WIDTH * 0.6f, 0.1f, Config::CAR_LENGTH * 0.6f, black);

    // ---- Rear turret box (slightly behind centre, +Z) ----
    float turretY = Config::CAR_HEIGHT * 0.75f;
    float turretZ = Config::CAR_LENGTH * 0.15f;
    DrawCube({0.0f, turretY, turretZ},
             Config::CAR_WIDTH * 0.5f, Config::CAR_HEIGHT * 0.4f,
             Config::CAR_LENGTH * 0.35f, black);
    // Turret top plate
    DrawCube({0.0f, turretY + Config::CAR_HEIGHT * 0.22f, turretZ},
             Config::CAR_WIDTH * 0.55f, 0.05f,
             Config::CAR_LENGTH * 0.4f, {120, 120, 130, 255});

    // ---- Emissive orange muzzle (front of turret, -Z) that flashes when firing ----
    // We don't have direct fire state here; use the hit timer / a flash based on
    // a small oscillation to suggest an active weapon. Use m_telegraph-like
    // pulse via GetTime().
    float muzzlePulse = 0.5f + 0.5f * std::sinf(GetTime() * 12.0f);
    Color muzzle = {255, static_cast<unsigned char>(120 * muzzlePulse), 0, 255};
    float muzzleY = turretY;
    float muzzleZ = turretZ - Config::CAR_LENGTH * 0.22f;
    DrawCube({0.0f, muzzleY, muzzleZ},
             Config::CAR_WIDTH * 0.25f, Config::CAR_HEIGHT * 0.2f,
             0.15f, muzzle);

    // ---- Wheels: black with red rim ----
    Color wheelColour = {20, 20, 25, 255};
    Color rimColour = {200, 40, 40, 255};
    float wheelYpos = -Config::CAR_HEIGHT * 0.2f + m_suspensionOffset * 0.5f;
    const float wheelX = Config::CAR_WIDTH * 0.5f + 0.05f;
    const float wheelZf = Config::CAR_LENGTH * 0.5f - 0.2f;
    const float wheelZr = -Config::CAR_LENGTH * 0.5f + 0.2f;
    float wheelSlots[4][2] = {
        {-wheelX, wheelZf}, {wheelX, wheelZf},
        {-wheelX, wheelZr}, {wheelX, wheelZr},
    };
    for (int i = 0; i < 4; ++i) {
        rlPushMatrix();
        rlTranslatef(wheelSlots[i][0], wheelYpos, wheelSlots[i][1]);
        rlRotatef(90.0f, 1.0f, 0.0f, 0.0f);
        rlRotatef(m_wheelSpin, 0.0f, 1.0f, 0.0f);
        DrawCylinder({0.0f, 0.0f, 0.0f}, VisualConfig::Car::WheelRimRadius,
                     VisualConfig::Car::WheelRimRadius, VisualConfig::Car::WheelWidth,
                     VisualConfig::Car::WheelSlices, wheelColour);
        DrawCylinder({0.0f, 0.0f, 0.0f}, VisualConfig::Car::WheelRimRadius * 0.5f,
                     VisualConfig::Car::WheelRimRadius * 0.5f,
                     VisualConfig::Car::WheelWidth * 0.6f, VisualConfig::Car::WheelSlices,
                     rimColour);
        rlPopMatrix();
    }

    rlPopMatrix();
}
