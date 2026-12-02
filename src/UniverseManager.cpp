#include "UniverseManager.h"

#include <cmath>
#include "raylib.h"

UniverseManager::UniverseManager()
    : m_currentUniverse(Config::Universe::ONE),
      m_targetUniverse(Config::Universe::ONE),
      m_transitionTimer(0.0f),
      m_switchCooldownTimer(0.0f) {}

float UniverseManager::GetTransitionProgress() const {
    if (m_transitionTimer <= 0.0f) return 0.0f;
    float p = 1.0f - (m_transitionTimer / Config::SWITCH_TRANSITION_TIME);
    if (p < 0.0f) p = 0.0f;
    if (p > 1.0f) p = 1.0f;
    return p;
}

bool UniverseManager::RequestSwitch(Config::Universe from, Config::Universe to) {
    if (m_transitionTimer > 0.0f) return false;   // already transitioning
    if (m_switchCooldownTimer > 0.0f) return false; // cooldown not ready
    if (from == to) return false;

    m_currentUniverse = from;
    m_targetUniverse = to;
    m_transitionTimer = Config::SWITCH_TRANSITION_TIME;
    return true;
}

bool UniverseManager::Update(float dt) {
    // Cooldown
    if (m_switchCooldownTimer > 0.0f) {
        m_switchCooldownTimer -= dt;
        if (m_switchCooldownTimer < 0.0f) m_switchCooldownTimer = 0.0f;
    }

    // Transition
    if (m_transitionTimer > 0.0f) {
        m_transitionTimer -= dt;
        if (m_transitionTimer <= 0.0f) {
            // Transition complete
            m_currentUniverse = m_targetUniverse;
            m_switchCooldownTimer = Config::SWITCH_COOLDOWN;
            return true;
        }
    }
    return false;
}

void UniverseManager::DrawTransition() const {
    if (m_transitionTimer <= 0.0f) return;

    float progress = 1.0f - (m_transitionTimer / Config::SWITCH_TRANSITION_TIME);
    unsigned char alpha = (unsigned char)(120 + 135 * std::sinf(progress * 3.14159f));

    // Full-screen translucent rectangle
    DrawRectangle(0, 0, Config::WINDOW_WIDTH, Config::WINDOW_HEIGHT,
                  {0, 0, 0, alpha});

    // Colour tint per universe
    Color tint;
    if (m_targetUniverse == Config::Universe::TWO) {
        tint = {128, 0, 128, (unsigned char)(60 + 40 * std::sinf(progress * 3.14159f))};
    } else {
        tint = {0, 80, 160, (unsigned char)(60 + 40 * std::sinf(progress * 3.14159f))};
    }
    DrawRectangle(0, 0, Config::WINDOW_WIDTH, Config::WINDOW_HEIGHT, tint);
}

void UniverseManager::Reset() {
    m_currentUniverse = Config::Universe::ONE;
    m_targetUniverse = Config::Universe::ONE;
    m_transitionTimer = 0.0f;
    m_switchCooldownTimer = 0.0f;
}
