#pragma once

#include "Config.h"
#include "raylib.h"

// Manages universe switch cooldown and transition timing. Game applies the
// actual switch changes when the transition completes.
class UniverseManager {
public:
    UniverseManager();

    // True while the fade transition is in progress (gameplay frozen).
    bool IsTransitioning() const { return m_transitionTimer > 0.0f; }

    Config::Universe GetCurrentUniverse() const { return m_currentUniverse; }
    Config::Universe GetTargetUniverse() const { return m_targetUniverse; }
    float GetSwitchCooldownRemaining() const { return m_switchCooldownTimer; }
    // 0 when not transitioning, 1 at the end of the transition.
    float GetTransitionProgress() const;

    // Request a switch. Returns true if the switch was initiated.
    bool RequestSwitch(Config::Universe from, Config::Universe to);

    // Call every frame. Returns true when the transition just completed.
    bool Update(float dt);

    // Draw full-screen translucent rect + tint during transition.
    void DrawTransition() const;

    void Reset();

private:
    Config::Universe m_currentUniverse;
    Config::Universe m_targetUniverse;
    float m_transitionTimer;      // counts down from SWITCH_TRANSITION_TIME
    float m_switchCooldownTimer;  // counts down from SWITCH_COOLDOWN
};
