#include "PreyCar.h"

#include <cmath>

#include "rlgl.h"
#include "VisualConfig.h"
#include "VisualDraw.h"

namespace {

float Lerp(float a, float b, float t) { return a + (b - a) * t; }
float Clamp01(float v) {
    if (v < 0.0f) return 0.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

// Wheel position (local, relative to car centre) for the four corners.
struct WheelPos {
    float x, z;
};
const WheelPos kWheels[4] = {
    {-Config::CAR_WIDTH * 0.5f - 0.1f,  Config::CAR_LENGTH * 0.5f - 0.2f},  // front left
    { Config::CAR_WIDTH * 0.5f + 0.1f,  Config::CAR_LENGTH * 0.5f - 0.2f},  // front right
    {-Config::CAR_WIDTH * 0.5f - 0.1f, -Config::CAR_LENGTH * 0.5f + 0.2f},  // rear left
    { Config::CAR_WIDTH * 0.5f + 0.1f, -Config::CAR_LENGTH * 0.5f + 0.2f},  // rear right
};

} // namespace

PreyCar::PreyCar()
    : Car(Config::MAX_SPEED, Config::ACCELERATION,
          Config::LANE_CHANGE_SPEED, Config::PREY_MAX_HP) {
    m_colour = Config::PREY_COLOUR;
}

void PreyCar::Draw(Config::Universe u) const {
    float bodyY = Config::CAR_HEIGHT * 0.5f + m_suspensionOffset;

    // Body colour (flash when invulnerable)
    Color bodyColour = m_colour;
    if (m_hitTimer > 0.0f) {
        int flash = static_cast<int>(GetTime() * 20.0f) % 2;
        bodyColour = flash ? ColorAlpha(bodyColour, 0.5f) : bodyColour;
    }

    // Smooth yaw/roll/pitch (reuse the base-class smoothing values via protected
    // access is not possible from const; recompute locally).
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
                               VisualConfig::Car::ShadowRadius, 130);

    // ---- Tapered body: two stacked boxes (lower wider, top narrower) ----
    Color top = bodyColour;
    Color side = {static_cast<unsigned char>(bodyColour.r * 0.7f),
                  static_cast<unsigned char>(bodyColour.g * 0.7f),
                  static_cast<unsigned char>(bodyColour.b * 0.7f), 255};
    Color front = {static_cast<unsigned char>(bodyColour.r * 0.5f),
                   static_cast<unsigned char>(bodyColour.g * 0.5f),
                   static_cast<unsigned char>(bodyColour.b * 0.5f), 255};

    // Lower body (wider)
    VisualDraw::DrawShadedBox(
        {0.0f, Config::CAR_HEIGHT * 0.25f, 0.0f},
        {Config::CAR_WIDTH * 1.05f, Config::CAR_HEIGHT * 0.55f,
         Config::CAR_LENGTH * 1.05f},
        top, side, front);
    // Upper body (narrower cabin base)
    VisualDraw::DrawShadedBox(
        {0.0f, Config::CAR_HEIGHT * 0.85f, 0.0f},
        {Config::CAR_WIDTH * 0.75f, Config::CAR_HEIGHT * 0.5f,
         Config::CAR_LENGTH * 0.7f},
        top, side, front);

    // ---- Hood: small box protruding forward (-Z) ----
    float hoodY = Config::CAR_HEIGHT * 0.45f;
    VisualDraw::DrawShadedBox(
        {0.0f, hoodY, -Config::CAR_LENGTH * 0.45f},
        {Config::CAR_WIDTH * 0.6f, Config::CAR_HEIGHT * 0.4f,
         Config::CAR_LENGTH * VisualConfig::Car::HoodLength},
        top, side, front);

    // ---- Dark windshield (a thin dark box on top, toward -Z) ----
    Color windshield = {20, 25, 35, 255};
    DrawCube({0.0f, Config::CAR_HEIGHT * 1.15f,
              -Config::CAR_LENGTH * 0.15f},
             Config::CAR_WIDTH * 0.6f, VisualConfig::Car::WindshieldHeight,
             Config::CAR_LENGTH * 0.2f, windshield);

    // ---- Spoiler: rear box at +Z ----
    float spoilerY = Config::CAR_HEIGHT * 0.9f;
    DrawCube({0.0f, spoilerY, Config::CAR_LENGTH * 0.45f},
             VisualConfig::Car::SpoilerWidth, VisualConfig::Car::SpoilerHeight,
             VisualConfig::Car::SpoilerDepth, {40, 40, 45, 255});

    // ---- Headlights (front, -Z), bright white/yellow ----
    Color headlight = {255, 255, 220, 255};
    float hlY = Config::CAR_HEIGHT * 0.35f;
    float hlZ = -Config::CAR_LENGTH * 0.52f;
    DrawCube({-Config::CAR_WIDTH * 0.3f, hlY, hlZ},
             VisualConfig::Car::HeadlightWidth, VisualConfig::Car::HeadlightHeight,
             VisualConfig::Car::HeadlightDepth, headlight);
    DrawCube({ Config::CAR_WIDTH * 0.3f, hlY, hlZ},
             VisualConfig::Car::HeadlightWidth, VisualConfig::Car::HeadlightHeight,
             VisualConfig::Car::HeadlightDepth, headlight);
    // Headlight glow
    if (VisualConfig::CurrentQuality() == VisualConfig::Quality::HIGH) {
        BeginBlendMode(BLEND_ADDITIVE);
        Color hlGlow = {255, 255, 180, 90};
        DrawCube({-Config::CAR_WIDTH * 0.3f, hlY, hlZ - 0.1f},
                 VisualConfig::Car::HeadlightWidth * 2.2f,
                 VisualConfig::Car::HeadlightHeight * 2.2f,
                 VisualConfig::Car::HeadlightDepth * 0.5f, hlGlow);
        DrawCube({ Config::CAR_WIDTH * 0.3f, hlY, hlZ - 0.1f},
                 VisualConfig::Car::HeadlightWidth * 2.2f,
                 VisualConfig::Car::HeadlightHeight * 2.2f,
                 VisualConfig::Car::HeadlightDepth * 0.5f, hlGlow);
        EndBlendMode();
    } else {
        Color hlGlow = {255, 255, 180, 120};
        DrawCube({-Config::CAR_WIDTH * 0.3f, hlY, hlZ - 0.1f},
                 VisualConfig::Car::HeadlightWidth * 1.3f,
                 VisualConfig::Car::HeadlightHeight * 1.3f,
                 VisualConfig::Car::HeadlightDepth * 0.5f, hlGlow);
        DrawCube({ Config::CAR_WIDTH * 0.3f, hlY, hlZ - 0.1f},
                 VisualConfig::Car::HeadlightWidth * 1.3f,
                 VisualConfig::Car::HeadlightHeight * 1.3f,
                 VisualConfig::Car::HeadlightDepth * 0.5f, hlGlow);
    }

    // ---- Tail lights (rear, +Z): red, brighten when braking ----
    Color taillight = m_brake ? Color{255, 40, 40, 255}
                              : Color{180, 30, 30, 255};
    float tlY = Config::CAR_HEIGHT * 0.35f;
    float tlZ = Config::CAR_LENGTH * 0.52f;
    DrawCube({-Config::CAR_WIDTH * 0.3f, tlY, tlZ},
             VisualConfig::Car::TaillightWidth, VisualConfig::Car::TaillightHeight,
             VisualConfig::Car::TaillightDepth, taillight);
    DrawCube({ Config::CAR_WIDTH * 0.3f, tlY, tlZ},
             VisualConfig::Car::TaillightWidth, VisualConfig::Car::TaillightHeight,
             VisualConfig::Car::TaillightDepth, taillight);

    // ---- Blinker lights: amber, flash while changing lanes ----
    if (IsBlinking()) {
        float flash = 0.5f + 0.5f * std::sinf(GetTime() * 10.0f);
        if (flash > 0.5f) {
            Color blinker = {255, 180, 0, 255};
            float blinkerY = Config::CAR_HEIGHT * 0.35f;
            float blinkerZ = Config::CAR_LENGTH * 0.55f;
            float blinkerX = Config::CAR_WIDTH * 0.35f;
            DrawCube({-blinkerX, blinkerY, blinkerZ},
                     VisualConfig::Car::TaillightWidth * 0.8f,
                     VisualConfig::Car::TaillightHeight * 0.8f,
                     VisualConfig::Car::TaillightDepth * 0.8f, blinker);
            DrawCube({blinkerX, blinkerY, blinkerZ},
                     VisualConfig::Car::TaillightWidth * 0.8f,
                     VisualConfig::Car::TaillightHeight * 0.8f,
                     VisualConfig::Car::TaillightDepth * 0.8f, blinker);
        }
    }

    // ---- Glowing blue underbody strip (centre, bottom) ----
    Color underbody = {0, 160, 255, 220};
    DrawCube({0.0f, 0.05f, 0.0f},
             Config::CAR_WIDTH * 0.5f, 0.06f, Config::CAR_LENGTH * 0.7f,
             underbody);

    // ---- Wheels: 4 cylinders that spin with speed ----
    Color wheelColour = {40, 40, 45, 255};
    Color rimColour = {150, 150, 160, 255};
    float wheelY = -Config::CAR_HEIGHT * 0.2f + m_suspensionOffset * 0.5f;
    for (const WheelPos& w : kWheels) {
        rlPushMatrix();
        rlTranslatef(w.x, wheelY, w.z);
        // Cylinder stands along Y; rotate around X to make it a wheel, then
        // spin around Y (axle) with m_wheelSpin.
        rlRotatef(90.0f, 1.0f, 0.0f, 0.0f);
        rlRotatef(m_wheelSpin, 0.0f, 1.0f, 0.0f);
        DrawCylinder({0.0f, 0.0f, 0.0f}, VisualConfig::Car::WheelRimRadius,
                     VisualConfig::Car::WheelRimRadius, VisualConfig::Car::WheelWidth,
                     VisualConfig::Car::WheelSlices, wheelColour);
        // Inner rim
        DrawCylinder({0.0f, 0.0f, 0.0f}, VisualConfig::Car::WheelRimRadius * 0.55f,
                     VisualConfig::Car::WheelRimRadius * 0.55f,
                     VisualConfig::Car::WheelWidth * 0.6f, VisualConfig::Car::WheelSlices,
                     rimColour);
        rlPopMatrix();
    }

    rlPopMatrix();
}
