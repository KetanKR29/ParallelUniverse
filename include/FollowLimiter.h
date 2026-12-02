#pragma once

#include "Config.h"

// FollowLimiter keeps the prey from overtaking the hunter in Universe 2.
// It does not modify positions directly in Game; instead it clamps the
// prey's Z and speed before they are applied.
// Behaviour: Encapsulation (limit logic isolated), O(1) per call.
class FollowLimiter {
public:
    FollowLimiter() = default;

    // Apply follow limit to the prey.
    // preyZ / preySpeed are in/out: clamped if the prey would pass the hunter.
    // Returns true if the limiter is currently active (blocking forward motion).
    // O(1).
    bool Apply(float& preyZ, float& preySpeed, float hunterZ, float hunterSpeed,
               float dt);

    bool IsBlocked() const { return m_blocked; }

private:
    bool m_blocked = false;
};
