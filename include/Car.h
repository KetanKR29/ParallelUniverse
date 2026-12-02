#pragma once

#include "GameObject.h"
#include "Config.h"
#include "raylib.h"

// Base car class: shared movement, lane-change, hit/damage logic.
// Visuals are shader-free: shaded boxes, spinning wheels, blob shadow.
// Behaviour: Inheritance (derives from GameObject), Encapsulation (state private).
class Car : public GameObject {
public:
    Car(float maxSpeed, float acceleration, float laneChangeSpeed, int maxHp);
    virtual ~Car() override = default;

    void SetAccelerate(bool v) { m_accelerate = v; }
    void SetBrake(bool v) { m_brake = v; }
    void SetTargetLane(int lane) { m_targetLane = lane; }
    void SetMovementParams(float maxSpeed, float acceleration, float laneChangeSpeed);
    void SetPosition(float x, float y, float z) {
        m_position = {x, y, z};
    }

    Vector3 GetPosition() const { return m_position; }
    int GetCurrentLane() const { return m_currentLane; }
    float GetSpeed() const { return m_speed; }
    int GetHP() const { return m_hp; }
    int GetMaxHP() const { return m_maxHp; }
    bool IsAlive() const { return m_hp > 0; }
    void SetSpeed(float v) { m_speed = v; }
    BoundingBox GetBounds() const override;
    bool IsInvulnerable() const { return m_hitTimer > 0.0f; }
    bool IsCaught() const { return m_caught; }
    bool IsBraking() const { return m_brake; }
    bool IsAccelerating() const { return m_accelerate; }

    // Blinker state (true while changing lanes)
    bool IsBlinking() const { return m_blinkerTimer > 0.0f; }
    void Hit();
    void TakeDamage(int dmg);
    void ResetHP();
    void SetCaught(bool v) { m_caught = v; }

    void Update(float dt) override;
    virtual void Draw(Config::Universe u) const = 0; // pure: each car type draws itself

protected:
    Vector3 m_position;
    Color m_colour;

    bool m_accelerate;
    bool m_brake;
    int m_targetLane;
    int m_currentLane;
    float m_speed;
    float m_maxSpeed;
    float m_acceleration;
    float m_laneChangeSpeed;
    mutable float m_yaw;
    mutable float m_roll;
    mutable float m_pitch;

    // Visual-only: lane-change blinker timer (flashes amber side lights)
    mutable float m_blinkerTimer;

    // Visual-only: wheel spin angle (degrees) and suspension bounce offset.
    mutable float m_wheelSpin;
    mutable float m_suspensionOffset;

    int m_hp;
    int m_maxHp;

    float m_hitTimer;
    float m_recoveryTimer;
    bool m_caught;
};
