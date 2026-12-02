#include "Car.h"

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

} // namespace

Car::Car(float maxSpeed, float acceleration, float laneChangeSpeed, int maxHp)
    : m_position{0.0f, Config::CAR_HEIGHT * 0.5f, 0.0f},
      m_colour{255, 255, 255, 255},
      m_accelerate(false),
      m_brake(false),
      m_targetLane(1),
      m_currentLane(1),
      m_speed(0.0f),
      m_maxSpeed(maxSpeed),
      m_acceleration(acceleration),
      m_laneChangeSpeed(laneChangeSpeed),
      m_yaw(0.0f),
      m_roll(0.0f),
      m_pitch(0.0f),
      m_blinkerTimer(0.0f),
      m_wheelSpin(0.0f),
      m_suspensionOffset(0.0f),
      m_hp(maxHp),
      m_maxHp(maxHp),
      m_hitTimer(0.0f),
      m_recoveryTimer(0.0f),
      m_caught(false) {}

void Car::SetMovementParams(float maxSpeed, float acceleration,
                            float laneChangeSpeed) {
    m_maxSpeed = maxSpeed;
    m_acceleration = acceleration;
    m_laneChangeSpeed = laneChangeSpeed;
}

BoundingBox Car::GetBounds() const {
    Vector3 halfSize = {
        Config::CAR_WIDTH * 0.5f,
        Config::CAR_HEIGHT * 0.5f,
        Config::CAR_LENGTH * 0.5f,
    };
    BoundingBox box;
    box.min = {m_position.x - halfSize.x, m_position.y - halfSize.y,
               m_position.z - halfSize.z};
    box.max = {m_position.x + halfSize.x, m_position.y + halfSize.y,
               m_position.z + halfSize.z};
    return box;
}

void Car::Hit() {
    if (m_hitTimer > 0.0f) return;
    m_speed *= Config::OBSTACLE_HIT_SPEED_FACTOR;
    if (m_speed < Config::MIN_SPEED) m_speed = Config::MIN_SPEED;
    m_hitTimer = Config::HIT_INVULN_TIME;
    m_recoveryTimer = Config::HIT_SLOW_RECOVERY;
}

void Car::TakeDamage(int dmg) {
    if (m_hitTimer > 0.0f) return;
    m_hp -= dmg;
    if (m_hp < 0) m_hp = 0;
    m_hitTimer = Config::HIT_INVULN_TIME;
    m_recoveryTimer = Config::HIT_SLOW_RECOVERY;
}

void Car::ResetHP() {
    m_hp = m_maxHp;
    m_hitTimer = 0.0f;
    m_recoveryTimer = 0.0f;
    m_caught = false;
}

void Car::Update(float dt) {
    // Timers
    if (m_hitTimer > 0.0f) {
        m_hitTimer -= dt;
        if (m_hitTimer < 0.0f) m_hitTimer = 0.0f;
    }
    if (m_recoveryTimer > 0.0f) {
        m_recoveryTimer -= dt;
        if (m_recoveryTimer < 0.0f) m_recoveryTimer = 0.0f;
    }

    // Speed
    if (m_accelerate) {
        m_speed += m_acceleration * dt;
    } else if (m_brake) {
        m_speed -= Config::BRAKE_DECEL * dt;
    } else {
        m_speed -= Config::DRAG_DECEL * dt;
    }

    if (m_speed < Config::MIN_SPEED) m_speed = Config::MIN_SPEED;
    if (m_speed > m_maxSpeed) m_speed = m_maxSpeed;

    // Forward movement (forward = -Z)
    m_position.z -= m_speed * dt;

    // Lane change: move X toward target lane centre
    float targetX = Config::LANE_CENTER_X[m_targetLane];
    float dx = targetX - m_position.x;
    float step = m_laneChangeSpeed * dt;

    if (dx > Config::LANE_CHANGE_EPSILON) {
        m_position.x += (dx < step) ? dx : step;
    } else if (dx < -Config::LANE_CHANGE_EPSILON) {
        m_position.x -= ((-dx) < step) ? (-dx) : step;
    }

    // Update lane index when settled
    if (std::abs(m_position.x - targetX) <= Config::LANE_CHANGE_EPSILON) {
        m_position.x = targetX;
        m_currentLane = m_targetLane;
    }

    // Visual-only: wheel spin scales with speed (degrees per second).
    m_wheelSpin += m_speed * 120.0f * dt;
    if (m_wheelSpin > 360.0f) m_wheelSpin -= 360.0f;

    // Visual-only: lane-change blinker (flashes while changing lanes)
    if (m_currentLane != m_targetLane) {
        m_blinkerTimer += dt;
    } else {
        m_blinkerTimer = 0.0f;
    }

    // Visual-only: suspension bounce (sine based on speed + time).
    m_suspensionOffset =
        std::sinf(GetTime() * 6.0f + m_position.z * 0.5f) *
        (m_speed / Config::MAX_SPEED) * VisualConfig::Car::SuspensionBounceAmp;
}

void Car::Draw(Config::Universe /*u*/) const {
    // Visual yaw/roll based on lane change state
    float targetYaw = 0.0f;
    float targetRoll = 0.0f;

    if (m_currentLane != m_targetLane) {
        int dir = (m_targetLane > m_currentLane) ? 1 : -1;
        targetYaw = dir * Config::MAX_YAW_DEG;
        targetRoll = dir * Config::MAX_ROLL_DEG;
    }

    // Smooth visual tilt back to 0
    float tiltLerp = 6.0f * GetFrameTime();
    if (tiltLerp > 1.0f) tiltLerp = 1.0f;
    // Use a mutable copy for smooth tilt since this is a const method.
    float yaw = m_yaw;
    float roll = m_roll;
    yaw += (targetYaw - yaw) * tiltLerp;
    roll += (targetRoll - roll) * tiltLerp;
    // Note: m_yaw/m_roll are mutable so we can persist the smooth values.
    m_yaw = yaw;
    m_roll = roll;

    // Body colour (flash when invulnerable)
    Color bodyColour = m_colour;
    if (m_hitTimer > 0.0f) {
        int flash = static_cast<int>(GetTime() * 20.0f) % 2;
        bodyColour = flash ? ColorAlpha(bodyColour, 0.5f) : bodyColour;
    }

    float bounce = m_suspensionOffset;
    float bodyY = Config::CAR_HEIGHT * 0.5f + bounce;

    rlPushMatrix();
    rlTranslatef(m_position.x, bodyY, m_position.z);
    rlRotatef(yaw, 0.0f, 1.0f, 0.0f);
    rlRotatef(roll, 1.0f, 0.0f, 0.0f);

    // Blob shadow under the car (drawn before transform children so it stays
    // flat on the ground).
    VisualDraw::DrawBlobShadow({m_position.x, 0.0f, m_position.z},
                               VisualConfig::Car::ShadowRadius, 120);

    // Body box (shaded: top brightest, sides medium, front darker).
    Color top = bodyColour;
    Color side = {static_cast<unsigned char>(bodyColour.r * 0.7f),
                  static_cast<unsigned char>(bodyColour.g * 0.7f),
                  static_cast<unsigned char>(bodyColour.b * 0.7f), 255};
    Color front = {static_cast<unsigned char>(bodyColour.r * 0.5f),
                   static_cast<unsigned char>(bodyColour.g * 0.5f),
                   static_cast<unsigned char>(bodyColour.b * 0.5f), 255};
    VisualDraw::DrawShadedBox({0.0f, 0.0f, 0.0f},
                              {Config::CAR_WIDTH, Config::CAR_HEIGHT,
                               Config::CAR_LENGTH},
                              top, side, front);

    rlPopMatrix();
}
